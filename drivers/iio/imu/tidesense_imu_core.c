// SPDX-License-Identifier: GPL-2.0-only
/* TideSense SPI IMUs with INT1 hard-IRQ CLOCK_MONOTONIC timestamps.
 * Register/IIO layout based on ncerzzk's rk3506 SC7U22 IIO driver.
 */
#include <linux/atomic.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/gpio/consumer.h>
#include <linux/hrtimer.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/irq.h>
#include <linux/ktime.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/spi/spi.h>
#include <linux/iio/buffer.h>
#include <linux/iio/events.h>
#include <linux/iio/iio.h>
#include <linux/iio/kfifo_buf.h>
#include <linux/iio/sysfs.h>

#include "tidesense_imu.h"

#define TIDE_IMU_SPI_MAX_PAYLOAD 16
#define TIDE_IMU_SPI_READ BIT(7)
#define TIDE_IMU_FSIN_DIVIDER 10
#define TIDE_IMU_FSIN_HIGH_NS 100000LL

struct tide_imu {
	struct spi_device *spi;
	const struct tide_imu_chip *chip;
	struct mutex lock, control_lock;
	u32 rate_hz;
	s64 period_ns;
	struct gpio_desc *fsin_gpio;
	int fsin_capture_irq;
	struct hrtimer fsin_timer;
	raw_spinlock_t fsin_lock;
	bool buffered, fsin_enabled, fsin_high;
	u32 fsin_divider, fsin_limit;
	u64 fsin_pulses, fsin_last_irq, fsin_rise_ns, fsin_last_irq_ns;
	u64 fsin_max_rise_delay_ns, fsin_max_high_ns, fsin_overruns;
	s64 irq_ns, last_ns;
	bool enabled, discard_first;
	atomic64_t irqs, pushed, spi_errors, not_ready, late_reads, buffer_drops;
	atomic64_t max_latency_ns, max_read_ns, gaps;
};
struct tide_imu_scan {
	__le16 axis[6];
	s64 timestamp __aligned(8);
};

static void tide_imu_max(atomic64_t *v, s64 n)
{
	s64 old = atomic64_read(v);

	while (n > old) {
		s64 prev = atomic64_cmpxchg(v, old, n);

		if (prev == old)
			break;
		old = prev;
	}
}

/* Keep each register access in one full-duplex transfer on SG2002 SPI. */
static int tide_imu_xfer(struct tide_imu *st, u8 reg, void *data, unsigned int len, bool read)
{
	u8 tx[TIDE_IMU_SPI_MAX_PAYLOAD + 1] = {}, rx[sizeof(tx)] = {};
	struct spi_transfer x = { .tx_buf = tx, .rx_buf = rx, .len = 2 };
	int ret;

	if (len > TIDE_IMU_SPI_MAX_PAYLOAD)
		return -EINVAL;
	/* Some chips need a harmless read before accessing a register. */
	if (st->chip->spi_preamble) {
		tx[0] = st->chip->whoami_reg | TIDE_IMU_SPI_READ;
		ret = spi_sync_transfer(st->spi, &x, 1);
		if (ret)
			goto error;
	}
	tx[0] = read ? reg | TIDE_IMU_SPI_READ : reg;
	if (!read)
		memcpy(tx + 1, data, len);
	x.len = len + 1;
	ret = spi_sync_transfer(st->spi, &x, 1);
	if (ret)
		goto error;
	if (read)
		memcpy(data, rx + 1, len);
	return 0;
error:
	atomic64_inc(&st->spi_errors);
	return ret;
}
int tide_imu_read(struct tide_imu *st, u8 reg, void *buf, unsigned int len)
{
	return tide_imu_xfer(st, reg, buf, len, true);
}
int tide_imu_write(struct tide_imu *st, u8 reg, u8 value)
{
	int ret = tide_imu_xfer(st, reg, &value, 1, false);

	usleep_range(1000, 1500);
	return ret;
}
int tide_imu_verify(struct tide_imu *st, u8 reg, u8 value)
{
	u8 got;
	int ret = tide_imu_read(st, reg, &got, 1);

	if (ret)
		return ret;
	if (got != value) {
		dev_err(&st->spi->dev, "reg %02x: got %02x expected %02x\n", reg, got, value);
		return -EIO;
	}
	return 0;
}
int tide_imu_write_checked(struct tide_imu *st, u8 reg, u8 value)
{
	int ret = tide_imu_write(st, reg, value);

	return ret ?: tide_imu_verify(st, reg, value);
}

/* GPIO is a non-sleeping MMIO controller. Never do SPI, PWM configuration,
 * logging or a busy wait on the rising-edge path. */
static enum hrtimer_restart tide_imu_fsin_fall(struct hrtimer *timer)
{
	struct tide_imu *st = container_of(timer, struct tide_imu, fsin_timer);
	unsigned long flags;
	u64 now;

	raw_spin_lock_irqsave(&st->fsin_lock, flags);
	gpiod_set_value(st->fsin_gpio, 0);
	now = ktime_get_ns();
	if (st->fsin_high)
		st->fsin_max_high_ns = max(st->fsin_max_high_ns, now - st->fsin_rise_ns);
	st->fsin_high = false;
	raw_spin_unlock_irqrestore(&st->fsin_lock, flags);
	return HRTIMER_NORESTART;
}

static void tide_imu_fsin_irq(struct tide_imu *st, u64 stamp)
{
	unsigned long flags;
	u64 rise;

	if (!st->fsin_gpio)
		return;
	raw_spin_lock_irqsave(&st->fsin_lock, flags);
	if (!st->fsin_enabled || (st->fsin_limit && st->fsin_pulses >= st->fsin_limit))
		goto out;
	if (++st->fsin_divider != TIDE_IMU_FSIN_DIVIDER)
		goto out;
	st->fsin_divider = 0;
	if (st->fsin_high) {
		/* Do not disguise a late falling edge as a new trigger. */
		++st->fsin_overruns;
		goto out;
	}
	gpiod_set_value(st->fsin_gpio, 1);
	rise = ktime_get_ns(); /* software bound after the GPIO MMIO write */
	st->fsin_high = true;
	st->fsin_rise_ns = rise;
	st->fsin_last_irq_ns = stamp;
	st->fsin_last_irq = atomic64_read(&st->irqs);
	++st->fsin_pulses;
	st->fsin_max_rise_delay_ns = max(st->fsin_max_rise_delay_ns, rise - stamp);
	hrtimer_start(&st->fsin_timer, ns_to_ktime(TIDE_IMU_FSIN_HIGH_NS), HRTIMER_MODE_REL_HARD);
out:
	raw_spin_unlock_irqrestore(&st->fsin_lock, flags);
}

/* control_lock serializes this with IIO enable/disable. */
static void tide_imu_fsin_disarm(struct tide_imu *st)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&st->fsin_lock, flags);
	st->fsin_enabled = false;
	raw_spin_unlock_irqrestore(&st->fsin_lock, flags);
	hrtimer_cancel(&st->fsin_timer);
	if (st->fsin_gpio)
		gpiod_set_value(st->fsin_gpio, 0);
	st->fsin_high = false;
}

static irqreturn_t tide_imu_irq(int irq, void *private)
{
	/* Capture immediately, before scheduling or any SPI transaction. */
	s64 now = ktime_get_ns();
	struct tide_imu *st = iio_priv(private);

	WRITE_ONCE(st->irq_ns, now);
	atomic64_inc(&st->irqs);
	tide_imu_fsin_irq(st, now);
	return IRQ_WAKE_THREAD;
}
static irqreturn_t tide_imu_thread(int irq, void *private)
{
	struct iio_dev *indio = private;
	struct tide_imu *st = iio_priv(indio);
	struct tide_imu_scan scan = {};
	s64 stamp = READ_ONCE(st->irq_ns), start = ktime_get_ns(), end;
	int ret;

	tide_imu_max(&st->max_latency_ns, start - stamp);
	mutex_lock(&st->lock);
	if (!st->enabled)
		goto out;
	ret = st->chip->read_axes(st, scan.axis);
	end = ktime_get_ns();
	tide_imu_max(&st->max_read_ns, end - stamp);
	if (ret < 0)
		goto out;
	if (st->discard_first) {
		st->discard_first = false;
		goto out; /* The first routed DRDY may describe data held during startup. */
	}
	if (!ret) {
		atomic64_inc(&st->not_ready);
		goto out;
	}
	/* BDU protects words, not an unlimited history. Never label a possibly
	 * overwritten sample with an old IRQ timestamp after a missed deadline.
	 */
	if (end - stamp >= st->period_ns) {
		atomic64_inc(&st->late_reads);
		goto out;
	}
	if (st->last_ns && stamp - st->last_ns > st->period_ns * 3 / 2)
		atomic64_inc(&st->gaps);
	st->last_ns = stamp;
	if (!st->buffered)
		goto out; /* Camera-only mode still reads/acknowledges every DRDY. */
	ret = iio_push_to_buffers_with_timestamp(indio, &scan, stamp);
	if (ret)
		atomic64_inc(&st->buffer_drops);
	else
		atomic64_inc(&st->pushed);
out:
	mutex_unlock(&st->lock);
	return IRQ_HANDLED;
}
static int tide_imu_run(struct tide_imu *st)
{
	bool armed = false;
	int ret;

	if (st->enabled)
		return 0;
	mutex_lock(&st->lock);
	st->last_ns = 0;
	st->discard_first = true;
	ret = st->chip->start(st, st->rate_hz);
	if (!ret) {
		st->enabled = true;
		/* Arm the GPIO before routing DRDY. Otherwise a held-high DRDY
		 * can lose its only edge while the GPIO IRQ is still masked.
		 */
		enable_irq(st->spi->irq);
		armed = true;
		ret = tide_imu_write_checked(st, st->chip->drdy_reg,
					     st->chip->drdy_value);
	}
	if (ret) {
		if (armed)
			disable_irq_nosync(st->spi->irq);
		st->enabled = false;
		st->chip->stop(st);
	}
	mutex_unlock(&st->lock);
	if (ret && armed)
		synchronize_irq(st->spi->irq);
	return ret;
}
static void tide_imu_halt(struct tide_imu *st)
{
	if (!st->enabled)
		return;
	disable_irq(st->spi->irq);
	mutex_lock(&st->lock);
	st->enabled = false;
	st->chip->stop(st);
	mutex_unlock(&st->lock);
}
static int tide_imu_enable(struct iio_dev *indio)
{
	struct tide_imu *st = iio_priv(indio);
	int ret;

	if (iio_device_get_clock(indio) != CLOCK_MONOTONIC)
		return -EINVAL;
	mutex_lock(&st->control_lock);
	ret = tide_imu_run(st);
	if (!ret) {
		mutex_lock(&st->lock);
		st->buffered = true;
		mutex_unlock(&st->lock);
	}
	mutex_unlock(&st->control_lock);
	return ret;
}
static int tide_imu_disable(struct iio_dev *indio)
{
	struct tide_imu *st = iio_priv(indio);

	mutex_lock(&st->control_lock);
	mutex_lock(&st->lock);
	st->buffered = false;
	mutex_unlock(&st->lock);
	if (!st->fsin_enabled)
		tide_imu_halt(st);
	mutex_unlock(&st->control_lock);
	return 0;
}
static const struct iio_buffer_setup_ops tide_imu_buffer_ops = {
	.postenable = tide_imu_enable, .predisable = tide_imu_disable,
};
static int tide_imu_read_raw(struct iio_dev *indio, const struct iio_chan_spec *ch,
		       int *val, int *val2, long mask)
{
	struct tide_imu *st = iio_priv(indio);

	if (mask == IIO_CHAN_INFO_SAMP_FREQ) {
		*val = READ_ONCE(st->rate_hz);
		return IIO_VAL_INT;
	}
	if (mask == IIO_CHAN_INFO_SCALE) {
		*val = 0;
		*val2 = ch->type == IIO_ACCEL ? st->chip->accel_scale :
					       st->chip->gyro_scale;
		return IIO_VAL_INT_PLUS_NANO;
	}
	return -EINVAL;
}
static int tide_imu_write_raw(struct iio_dev *indio, const struct iio_chan_spec *ch,
			int val, int val2, long mask)
{
	struct tide_imu *st = iio_priv(indio);
	int ret;

	if (mask != IIO_CHAN_INFO_SAMP_FREQ || val2)
		return -EINVAL;
	if (val != st->chip->default_rate &&
	    (!st->chip->alternate_rate || val != st->chip->alternate_rate))
		return -EINVAL;
	ret = iio_device_claim_direct_mode(indio);
	if (ret)
		return ret;
	mutex_lock(&st->control_lock);
	if (st->enabled || st->fsin_enabled || st->buffered) {
		ret = -EBUSY;
	} else {
		WRITE_ONCE(st->rate_hz, val);
		st->period_ns = NSEC_PER_SEC / val;
		ret = 0;
	}
	mutex_unlock(&st->control_lock);
	iio_device_release_direct_mode(indio);
	return ret;
}
static ssize_t diagnostics_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct tide_imu *st = iio_priv(dev_to_iio_dev(dev));

	return scnprintf(buf, PAGE_SIZE,
		"irq_count=%lld\nframes_pushed=%lld\nspi_errors=%lld\nnot_ready=%lld\n"
		"late_reads=%lld\nbuffer_drops=%lld\ngaps=%lld\nmax_irq_thread_latency_ns=%lld\nmax_irq_to_read_ns=%lld\n",
		atomic64_read(&st->irqs), atomic64_read(&st->pushed),
		atomic64_read(&st->spi_errors), atomic64_read(&st->not_ready),
		atomic64_read(&st->late_reads), atomic64_read(&st->buffer_drops),
		atomic64_read(&st->gaps), atomic64_read(&st->max_latency_ns), atomic64_read(&st->max_read_ns));
}
/* In continuous stereo mode, the left sensor drives the shared FSIN net.
 * Capture the edge in the same clock domain as the IMU DRDY interrupt. */
static irqreturn_t tide_imu_fsin_capture(int irq, void *private)
{
	s64 now = ktime_get_ns();
	struct iio_dev *indio = private;

	iio_push_event(indio, IIO_UNMOD_EVENT_CODE(IIO_COUNT, 0, IIO_EV_TYPE_CHANGE,
						    IIO_EV_DIR_RISING), now);
	return IRQ_HANDLED;
}

static int tide_imu_fsin_read_event(struct iio_dev *indio, const struct iio_chan_spec *chan,
			     enum iio_event_type type, enum iio_event_direction dir)
{
	struct tide_imu *st = iio_priv(indio);

	return READ_ONCE(st->fsin_capture_irq) > 0;
}

/* Called with control_lock held, or after unregistering the IIO device. */
static void tide_imu_fsin_stop_capture(struct iio_dev *indio)
{
	struct tide_imu *st = iio_priv(indio);

	if (st->fsin_capture_irq > 0) {
		free_irq(st->fsin_capture_irq, indio);
		WRITE_ONCE(st->fsin_capture_irq, 0);
	}
	/* Remain high-impedance until output mode is explicitly requested. */
}

static int tide_imu_fsin_write_event(struct iio_dev *indio, const struct iio_chan_spec *chan,
			      enum iio_event_type type, enum iio_event_direction dir, int enable)
{
	struct tide_imu *st = iio_priv(indio);
	int ret = 0, irq;

	if (!st->fsin_gpio)
		return -ENODEV;
	mutex_lock(&st->control_lock);
	if (!enable) {
		tide_imu_fsin_stop_capture(indio);
		goto out;
	}
	if (st->fsin_capture_irq)
		goto out;
	if (st->fsin_enabled) {
		ret = -EBUSY;
		goto out;
	}
	ret = gpiod_direction_input(st->fsin_gpio);
	if (ret)
		goto out;
	irq = gpiod_to_irq(st->fsin_gpio);
	if (irq <= 0) {
		ret = irq ?: -EINVAL;
		goto out;
	}
	ret = request_irq(irq, tide_imu_fsin_capture, IRQF_TRIGGER_RISING, "ov9281-fsin", indio);
	if (!ret)
		WRITE_ONCE(st->fsin_capture_irq, irq);
out:
	mutex_unlock(&st->control_lock);
	return ret;
}

static ssize_t fsin_enable_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct tide_imu *st = iio_priv(dev_to_iio_dev(dev));

	return scnprintf(buf, PAGE_SIZE, "%u\n", READ_ONCE(st->fsin_enabled));
}
static ssize_t fsin_enable_store(struct device *dev, struct device_attribute *attr,
				const char *buf, size_t count)
{
	struct tide_imu *st = iio_priv(dev_to_iio_dev(dev));
	unsigned long flags;
	bool enable;
	int ret = kstrtobool(buf, &enable);

	if (ret)
		return ret;
	if (!st->fsin_gpio)
		return -ENODEV;
	mutex_lock(&st->control_lock);
	if (enable && !st->fsin_enabled) {
		if (st->fsin_capture_irq) {
			ret = -EBUSY;
			goto unlock;
		}
		ret = gpiod_direction_output(st->fsin_gpio, 0);
		if (ret)
			goto unlock;
		/* Start/read the IMU first; do not trigger on held startup data. */
		ret = tide_imu_run(st);
		if (!ret) {
			raw_spin_lock_irqsave(&st->fsin_lock, flags);
			st->fsin_divider = 0;
			st->fsin_pulses = 0;
			st->fsin_last_irq = 0;
			st->fsin_last_irq_ns = 0;
			st->fsin_rise_ns = 0;
			st->fsin_max_rise_delay_ns = 0;
			st->fsin_max_high_ns = 0;
			st->fsin_overruns = 0;
			st->fsin_enabled = true;
			raw_spin_unlock_irqrestore(&st->fsin_lock, flags);
		}
	} else if (!enable && st->fsin_enabled) {
		tide_imu_fsin_disarm(st);
		if (!st->buffered)
			tide_imu_halt(st);
	}
unlock:
	mutex_unlock(&st->control_lock);
	return ret ?: count;
}
static ssize_t fsin_pulse_limit_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct tide_imu *st = iio_priv(dev_to_iio_dev(dev));

	return scnprintf(buf, PAGE_SIZE, "%u\n", READ_ONCE(st->fsin_limit));
}
static ssize_t fsin_pulse_limit_store(struct device *dev, struct device_attribute *attr,
				const char *buf, size_t count)
{
	struct tide_imu *st = iio_priv(dev_to_iio_dev(dev));
	u32 n;
	int ret = kstrtou32(buf, 10, &n);

	if (ret || n > 10000000)
		return ret ?: -EINVAL;
	mutex_lock(&st->control_lock);
	if (st->fsin_enabled)
		ret = -EBUSY;
	else
		st->fsin_limit = n;
	mutex_unlock(&st->control_lock);
	return ret ?: count;
}
static ssize_t fsin_diagnostics_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct tide_imu *st = iio_priv(dev_to_iio_dev(dev));
	unsigned long flags;
	u32 limit;
	bool enabled;
	u64 pulses, irq, stamp, rise, delay, high, overruns;

	/* Only snapshot under the IRQ lock; formatting must not delay FSIN. */
	raw_spin_lock_irqsave(&st->fsin_lock, flags);
	enabled = st->fsin_enabled;
	limit = st->fsin_limit;
	pulses = st->fsin_pulses;
	irq = st->fsin_last_irq;
	stamp = st->fsin_last_irq_ns;
	rise = st->fsin_rise_ns;
	delay = st->fsin_max_rise_delay_ns;
	high = st->fsin_max_high_ns;
	overruns = st->fsin_overruns;
	raw_spin_unlock_irqrestore(&st->fsin_lock, flags);
	return scnprintf(buf, PAGE_SIZE,
	 "available=%u\nenable=%u\ndivider=10\npulse_width_ns=100000\npulse_limit=%u\n"
	 "pulses=%llu\nlast_irq_count=%llu\nlast_irq_ns=%llu\nlast_gpio_write_ns=%llu\n"
	 "max_irq_to_gpio_write_ns=%llu\nmax_gpio_high_ns=%llu\noverruns=%llu\n",
	 !!st->fsin_gpio, enabled, limit, pulses, irq, stamp, rise, delay, high, overruns);
}
static IIO_DEVICE_ATTR_RW(fsin_enable, 0);
static IIO_DEVICE_ATTR_RW(fsin_pulse_limit, 0);
static IIO_DEVICE_ATTR_RO(fsin_diagnostics, 0);
static IIO_DEVICE_ATTR_RO(diagnostics, 0);
static ssize_t sampling_frequency_available_show(struct device *dev,
						 struct device_attribute *attr, char *buf)
{
	struct tide_imu *st = iio_priv(dev_to_iio_dev(dev));

	if (st->chip->alternate_rate)
		return sysfs_emit(buf, "%u %u\n", st->chip->default_rate,
				  st->chip->alternate_rate);
	return sysfs_emit(buf, "%u\n", st->chip->default_rate);
}
static IIO_DEVICE_ATTR(in_accel_sampling_frequency_available, 0444,
		       sampling_frequency_available_show, NULL, 0);
static IIO_DEVICE_ATTR(in_anglvel_sampling_frequency_available, 0444,
		       sampling_frequency_available_show, NULL, 0);
static struct attribute *tide_imu_attrs[] = {
	&iio_dev_attr_in_accel_sampling_frequency_available.dev_attr.attr,
	&iio_dev_attr_in_anglvel_sampling_frequency_available.dev_attr.attr,
	&iio_dev_attr_diagnostics.dev_attr.attr,
	&iio_dev_attr_fsin_enable.dev_attr.attr,
	&iio_dev_attr_fsin_pulse_limit.dev_attr.attr,
	&iio_dev_attr_fsin_diagnostics.dev_attr.attr, NULL
};
static const struct attribute_group tide_imu_group = { .attrs = tide_imu_attrs };
static const struct iio_info tide_imu_info = {
	.read_raw = tide_imu_read_raw, .write_raw = tide_imu_write_raw, .attrs = &tide_imu_group,
	.read_event_config = tide_imu_fsin_read_event, .write_event_config = tide_imu_fsin_write_event,
};
#define TIDE_IMU_CHAN(type_, axis_, index_) { .type = type_, .modified = 1, \
	.channel2 = IIO_MOD_##axis_, .scan_index = index_, \
	.info_mask_shared_by_type = BIT(IIO_CHAN_INFO_SCALE) | BIT(IIO_CHAN_INFO_SAMP_FREQ), \
	.scan_type = { .sign = 's', .realbits = 16, .storagebits = 16, .endianness = IIO_LE } }
static const struct iio_event_spec tide_imu_fsin_event = {
	.type = IIO_EV_TYPE_CHANGE,
	.dir = IIO_EV_DIR_RISING,
	.mask_separate = BIT(IIO_EV_INFO_ENABLE),
};
static const struct iio_chan_spec tide_imu_channels[] = {
	TIDE_IMU_CHAN(IIO_ACCEL, X, 0), TIDE_IMU_CHAN(IIO_ACCEL, Y, 1), TIDE_IMU_CHAN(IIO_ACCEL, Z, 2),
	TIDE_IMU_CHAN(IIO_ANGL_VEL, X, 3), TIDE_IMU_CHAN(IIO_ANGL_VEL, Y, 4), TIDE_IMU_CHAN(IIO_ANGL_VEL, Z, 5),
	IIO_CHAN_SOFT_TIMESTAMP(6),
	{ .type = IIO_COUNT, .channel = 0, .indexed = 1, .scan_index = -1,
	  .event_spec = &tide_imu_fsin_event, .num_event_specs = 1 },
};
static const unsigned long tide_imu_masks[] = { GENMASK(5, 0), 0 };
static void tide_imu_shutdown(void *private)
{
	struct iio_dev *indio = private;
	struct tide_imu *st = iio_priv(indio);

	tide_imu_fsin_stop_capture(indio);
	tide_imu_fsin_disarm(st);
	tide_imu_halt(st);
}

static int tide_imu_detect(struct tide_imu *st)
{
	/* Check Silan first. The ST identity address holds axis data on SC7U22. */
	static const struct tide_imu_chip * const chips[] = {
		&tide_imu_sc7u22,
		&tide_imu_lsm6dso,
	};
	unsigned int i;
	u8 id;
	int ret;

	/* Older device trees identify the SC7U22 directly. */
	st->chip = &tide_imu_sc7u22;
	if (!of_device_is_compatible(st->spi->dev.of_node, "tidesense,imu"))
		return 0;

	for (i = 0; i < ARRAY_SIZE(chips); ++i) {
		st->chip = chips[i];
		ret = tide_imu_read(st, st->chip->whoami_reg, &id, sizeof(id));
		if (ret)
			return ret;
		if (id == st->chip->whoami_value)
			return 0;
	}
	return dev_err_probe(&st->spi->dev, -ENODEV, "unrecognized IMU on SPI2\n");
}

static int tide_imu_probe(struct spi_device *spi)
{
	struct iio_dev *indio;
	struct tide_imu *st;
	struct iio_buffer *buffer;
	int ret;

	if (spi->irq <= 0)
		return dev_err_probe(&spi->dev, -EINVAL, "INT1 IRQ required\n");
	indio = devm_iio_device_alloc(&spi->dev, sizeof(*st));
	if (!indio)
		return -ENOMEM;
	st = iio_priv(indio);
	st->spi = spi;
	mutex_init(&st->lock);
	mutex_init(&st->control_lock);
	raw_spin_lock_init(&st->fsin_lock);
	hrtimer_init(&st->fsin_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL_HARD);
	st->fsin_timer.function = tide_imu_fsin_fall;
	st->fsin_gpio = devm_gpiod_get_optional(&spi->dev, "fsin", GPIOD_OUT_LOW);
	if (IS_ERR(st->fsin_gpio))
		return PTR_ERR(st->fsin_gpio);
	if (st->fsin_gpio) {
		u32 mux[3], v;
		void __iomem *reg;

		if (gpiod_cansleep(st->fsin_gpio))
			return dev_err_probe(&spi->dev, -EINVAL, "FSIN requires non-sleeping GPIO\n");
		/* This SDK lacks a pinctrl mapping for the PWR pad. DT supplies
		 * register/mask/value; never switch to independently clocked PWM. */
		ret = of_property_read_u32_array(spi->dev.of_node, "silan,fsin-pinmux", mux, 3);
		if (ret)
			return ret;
		reg = devm_ioremap(&spi->dev, mux[0], 4);
		if (!reg)
			return -ENOMEM;
		v = readl(reg);
		writel((v & ~mux[1]) | (mux[2] & mux[1]), reg);
	}
	spi->mode = SPI_MODE_3;
	spi->max_speed_hz = min(spi->max_speed_hz, 1000000U);
	spi->bits_per_word = 8;
	spi->rt = true; /* Keep the SPI pump schedulable alongside the IRQ thread. */
	ret = spi_setup(spi);
	if (ret)
		return ret;
	ret = tide_imu_detect(st);
	if (ret)
		return ret;
	st->rate_hz = st->chip->default_rate;
	st->period_ns = NSEC_PER_SEC / st->rate_hz;
	ret = st->chip->init(st);
	if (ret)
		return ret;
	indio->name = st->chip->name;
	indio->info = &tide_imu_info;
	indio->modes = INDIO_DIRECT_MODE | INDIO_BUFFER_SOFTWARE;
	indio->channels = tide_imu_channels;
	indio->num_channels = ARRAY_SIZE(tide_imu_channels);
	indio->available_scan_masks = tide_imu_masks;
	indio->setup_ops = &tide_imu_buffer_ops;
	ret = iio_device_set_clock(indio, CLOCK_MONOTONIC);
	if (ret)
		return ret;
	buffer = devm_iio_kfifo_allocate(&spi->dev);
	if (!buffer)
		return -ENOMEM;
	iio_device_attach_buffer(indio, buffer);
	irq_set_status_flags(spi->irq, IRQ_NOAUTOEN);
	ret = devm_request_threaded_irq(&spi->dev, spi->irq, tide_imu_irq, tide_imu_thread,
				IRQF_ONESHOT, indio->name, indio);
	if (ret)
		return ret;
	ret = devm_add_action_or_reset(&spi->dev, tide_imu_shutdown, indio);
	if (ret)
		return ret;
	ret = devm_iio_device_register(&spi->dev, indio);
	if (!ret)
		dev_info(&spi->dev, "%s %u Hz INT1 IRQ %d, hard-IRQ monotonic timestamps\n",
			 indio->name, st->rate_hz, spi->irq);
	return ret;
}
static const struct of_device_id tide_imu_of[] = {
	{ .compatible = "tidesense,imu" },
	{ .compatible = "silan,sc7u22" },
	{}
};
MODULE_DEVICE_TABLE(of, tide_imu_of);
static const struct spi_device_id tide_imu_ids[] = { { "sc7u22", 0 }, {} };
MODULE_DEVICE_TABLE(spi, tide_imu_ids);
/* SPI uevents strip the vendor prefix from the TideSense DT compatible. */
MODULE_ALIAS("spi:imu");

static struct spi_driver tide_imu_driver = {
	.driver = { .name = "tidesense-imu", .of_match_table = tide_imu_of },
	.probe = tide_imu_probe, .id_table = tide_imu_ids,
};
module_spi_driver(tide_imu_driver);
MODULE_DESCRIPTION("TideSense SC7U22 and LSM6DSO INT1 timestamped IIO IMUs");
MODULE_LICENSE("GPL");
