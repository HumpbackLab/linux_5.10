/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2023. All rights reserved.
 */

#ifndef PCIE_WING_H
#define PCIE_WING_H

#include <linux/phy/phy.h>
#include <linux/clk.h>

#include <linux/irq.h>
#include <linux/msi.h>
#include <linux/pci.h>
#include <linux/platform_device.h>
#include <linux/of_gpio.h>

#include <linux/pci-epc.h>
#include <linux/pci-epf.h>

#define HI_PCIE_FPGA 1
#define MAX_MSI_IRQS 32
#define MAX_MSI_CTRLS (MAX_MSI_IRQS / 32)

#define to_wing_pcie_from_port(port)                                           \
	container_of((port), struct wing_pcie, port)

#define PCIE_MSI_ADDR_LO 0x820
#define PCIE_MSI_ADDR_HI 0x824

/* PCIe controller: 0x6100000 */
#define AP_IOB_TX_REG_BASE 0x00000
#define REG_IOB_TXATU_CONTROL_0 0x00000
#define IOB_TXATU_WORK_MODE BIT(1)
#define IOB_TXATU_ENABLE BIT(0)
#define REG_IOB_TXATU_REGION_SIZE 0x0000c
#define IOB_TXATU_REGION_SIZE 0x1fe00000
#define REG_IOB_TXATU_BASE_ADDR_L 0x00010
#define REG_IOB_TXATU_BASE_ADDR_H 0x00014
#define IOB_TXATU_BASE_ADDR_L 0x20200000
#define REG_IOB_TXATU_TAR_ADDR_L 0x00018
#define REG_IOB_TXATU_TAR_ADDR_H 0x0001c
#define IOB_TXATU_TAR_ADDR_L 0x20200000
#define REG_IOB_TX_ECAM_CONTROL0 0x00600
#define IOB_TX_ECAM_START_BUS 0x0
#define REG_IOB_TX_ECAM_CONTROL1 0x00604
#define IOB_TX_ECAM_CONTROL 0x80000014
#define REG_IOB_TX_ECAM_BASE_ADDR_L 0x00608
#define IOB_TX_ECAM_BASE_ADDR_L 0x20000000
#define REG_IOB_RX_MSI_MSIX_ADDR_LOW 0x6208
#define REG_IOB_RX_MSI_MSIX_ADDR_HIGH 0x6204
#define REG_IOB_RX_MSI_MSIX_CTRL 0x6200
#define IOB_RX_MSI_MSIX_CTRL_ATTR 0x1f0
#define IOB_RX_MSI_MSIX_CTRL_ENABLE 0x1f1
#define REG_IOB_RX_MSI_INT_ADDR_LOW 0x5048
#define REG_IOB_RX_MSI_INT_ADDR_HIGH 0x5044
#define REG_IOB_RX_MSI_INT_CTRL 0x5040
#define IOB_RX_MSI_INT_CTRL_ATTR 0x1f2

#define AP_IOB_RX_REG_BASE 0x4000
#define REG_IOB_RXATU_CONTROL0 0x0
#define IOB_RXATU_ENABLE BIT(0)
#define IOB_RXATU_FUNC_MODE BIT(1)
#define REG_IOB_RXATU_CONTROL1 0x4
#define REG_IOB_RXATU_CONTROL2 0x8
#define REG_IOB_RXATU_REGION_SIZE 0xC
#define RXATU_REGION_SIZE 0x800000
#define REG_IOB_RXATU_BASE_ADDR_L 0x10
#define REG_IOB_RXATU_BASE_ADDR_H 0x14
#define REG_IOB_RXATU_TAR_ADDR_L 0x18
#define REG_IOB_RXATU_TAR_ADDR_H 0x1C

#define REG_PCIE_MSI_MASK 0x080f4
#define PCIE_MSI_MASK 0x0
#define REG_PCIE_MSI_STATUS 0x080f8
#define PCIE_MSI_STATUS 0xffffffff
#define PORT_INTX_INTERRUPT_MODE 0x2
#define REG_PORT_INTX_ASSERT_MASK 0x081b0
#define REG_PORT_INTX_DEASSERT_MASK 0x081b4
#define REG_PORT_INTX_ASSERT_STATUS 0x081b8
#define PORT_INTX_ASSERT_STATUS 0xffff
#define REG_PORT_INTX_DEASSERT_STATUS 0x081bc
#define PORT_INTX_DEASSERT_STATUS 0xffff
#define PORT_INTX_MASK 0x0
#define REG_AP_PORT_EN 0x08800
#define REG_AP_APB_SYN_RST 0x08810
#define REG_AP_AXI_SYN_RST 0x08814
#define AP_CFGSPACE_NRST_VAL 0x1
#define AP_CFGSPACE_RST_VAL 0x0
#define WAIT_AP_CFGSPACE_RST_TIME 1000

/* Set EP interrupt */
#define AP_INT_REG_BASE 0xc000
#define AP_INT_REG_EP_PORT_OFFSET 0x1000
#define REG_INT_REQ_CTRL 0xa0
#define INT_REQ_SET BIT(0)
#define INT_REQ_VECTOR_SHIFT BIT(1)
#define INT_REQ_DEASSERT BIT(12)
#define INT_REQ_SET_DELAY_TIME 1000
/* Set EP bar */
#define REG_TL_CORE_PF_REG_BASE 0x31000
#define REG_PFN_BAR0_MASK 0x10
#define TL_CFG_PF_NUM 0x200
#define REG_PFN_BARN_ENABLE 0x3102c
#define BAR_ENABLE_VAL 0x3f
/* PCIe Core Registor - EPF_CGFSPACE */
#define REG_EPF_CFGSPACE_BASE 0x40000
#define CFGSPACE_PORT_NUM_OFFSET 0x1000
#define REG_PCIHDR_CMDSTS 0x4
#define REG_ENABLE_EP_MEM 0x6
#define MSI_CAP_HEADER 0x80
#define MSI_EXT_DATA_ENABLE BIT(26)
#define MSI_EXT_DATA_CAP BIT(25)
#define MSI_64BIT_ENABLE BIT(23)
#define MSI_MULT_MSG_ENBALE 0x5a0000
#define EP_MSI_ENABLE BIT(16)
#define REG_MSI_MESSAGE_CONTROL 0x82
#define MSI_CAP_MMC_SHIFT 1
#define MSI_CAP_MMC_MASK (7 << MSI_CAP_MMC_SHIFT)
#define MSI_CAP_MME_SHIFT 4
#define MSI_CAP_MSI_EN_MASK 0x1
#define MSI_CAP_MME_MASK (7 << MSI_CAP_MME_SHIFT)
#define REG_MSI_MESSAGE_ADDR_L32 0x84
#define REG_MESSAGE_ADDR_U32 0x88

/* PCIe controller: 0x6140000 */
#define PCIE_CFGSPACE_OFFSET 0x40000
#define PCIHDR_BUS_NUM 0x40018
#define SEC_LAT_TIMER_MASK (0xff << 24)
#define PCIHDR_BUS_NUM_SET 0x00ff0100
#define REG_LINK_CAPBILITY 0x4004c
#define MAX_LINK_WIDTH_SPEED 0x79ec43
#define MAX_LINK_WIDTH (0x3f << 4)
#define MAX_LINK_WIDTH_OFFSET 0x4
#define REG_LINK_CTRL_STATUS2 0x40070
#define TARGET_LINK_SPEED_MASK 0xf
#define WING_BAR_TYPE BIT(0)
#define WING_BAR_WIDTH BIT(2)
#define MAX_PAYLOAD_SIZE_SUPPORT 0x7
#define MAX_PAYLOAD_SIZE_VAL 0x1
#define DEVICE_CTRL_STATUS 0x40048
#define MAX_PAYLOAD_SIZE_MASK 0xe0
#define MAX_READ_REQUEST_SIZE_MASK 0x7000
#define MAX_PAYLOAD_SIZE 0X20
#define MAX_READ_REQUEST_SIZE 0x2000
#define LINK_CTRL_STATUS 0x40050
#define SLOT_CTRL_STATUS 0x40058
#define ROOT_CTRL_STATUS 0x4005C
#define COMMON_CLK_CFG BIT(6)
#define LINK_CTRL_STATUS_VAL 0x10430040

/* PCIe controller: 0x615e000 */
#define REG_PORT_RESET 0x5e000
#define PORT_CTRL_SFT_RST 0x0
#define PORT_CTRL_SFT_NRST 0x1
#define REG_PHY_RESET 0x5e004
#define PORT_STICKY_SFT_RST 0x0
#define REG_PCS_SOFT_REST 0x5e00c
#define CANCEL_PCS_SOFT_REST 0x0
#define REG_PCIE_CORE_TL_COM_SFT_RST 0x5e014
#define CORE_TL_COM_SFT_RST 0x0
#define REG_PCIE_CORE_PHY_COM_SFT_RST 0x5e018
#define CORE_PHY_COM_SFT_RST 0x0
#define REG_PORT_EN 0x5e400
#define PORT_EN 0x1
#define REG_GLB_PCIEC_MODE_SEL 0x5e434
#define PCIE_RC_MODE 0x1
#define PCIE_EP_MODE 0x0
#define REG_CORE_GLB_MISC_0 0x5e700
#define HIPCIEC_PHY_MODE 0x1
#define REG_PCIE_LINK_DOWN_CLR_PORT_EN 0x5e760
#define RC_LINK_DOWN_NOT_CLEAR_PORT_EN 0x0
#define EP_LINK_DOWN_NOT_CLEAR_PORT_EN 0x1
#define RC_LINK_DOWN_RST_EN 0x1
#define EP_LINK_DOWN_RST_EN 0x0

/* PCIe CORE Registers - DL_REG:0x6160000 */
#define REG_DL_INT_STATUS 0x60088
#define DL_UP_INT_STATUS 0x40000
#define DL_DOWN_INT_STATUS BIT(17)
#define DL_LINK_UP_STATE BIT(18)
#define REG_DL_INT_MASK 0x6008c
#define DL_INT_MASK 0x40000
#define REG_INIT_FC_SEND_EN 0x600dc
#define RC_INIT_FC_SEND_EN 0x0
#define EP_INIT_FC_SEND_EN 0x1
#define LINK_DOWN_MAX_RETRIES 10
#define LINK_WAIT_MAX_RETRIES 1000
#define LINK_WAIT_DELAY_PER_TIME 1000

/* PCIe controller: 0x6170000 */
#define REG_MAC_INT_STATUS 0x70054
#define MAC_LTSSM_ST 0x3F000000U
#define REG_MAC_REG_EQ_INIT_COEFF_CFG 0x700c8
#define PRESET_COEFF_TABLE_MODE_SEL 0x59000000
#define REG_MAC_LANE_NUM_WAIT_TIMER 0x702c8
#define WAIT_LINK_NUM_TIMER_UP_MASK 0x7ff0000U
#define WAIT_LINK_NUM_TIMER_UP_SHIFT 16
#define WAIT_LINK_NUM_TIMER_UP_VAL 0x1f4
#define REG_MAC_ENTER_LPBK_DISABLE 0x702ec
#define AUTO_SPEED_CHANGE_EN BIT(9)
#define FIRST_AUTO_SPEED_CHANGE_EN BIT(8)
#define CORE_CLK_FREQUENCY_RC 0x6265a300
#define CORE_CLK_FREQUENCY_EP 0x6265a000
#define MAC_LANE_REVERSE_CFG 0x7036c
#define MAC_LANE_REVERSE_CFG_VAL 0x80
#define REG_RXIDLE_DELAY_TIME 0x703cc
#define REG_RXIDLE_DELAY_TIME_VAL 0x304
#define REG_MAC_REG_USE_FIX_CORE_CLK_EN 0x704ec
#define CORE_CLK_FREQUENCY_LOW_POWER 0x641400
#define REG_MAC_LTSSM_TRACER_CFG0 0x702dc
#define TRACE_RX_DATA_ADVANCED_MODE BIT(31)
#define MAC_REG_LTSSM_TRACER_INPUT 0x70050
#define LTSSM_TRACER_RECAP BIT(0)
#define LTSSM_TRACER_CAP_MODE BIT(1)
#define REG_MAC_REG_LTSSM_TRACERADDR 0x702f8
#define LTSSM_TRACER_RADDR_MASK 0x3f
#define REG_MAC_REG_LTSSM_TRACER_LAST_ADDR 0x70088
#define MAC_RX_TERMATION 0x70524
#define MAC_RX_TERMATION_STATE 0xf0001

#define REG_LTSSM_TRACER_OUTPUT_1 0x70084
#define SUCCESSFUL_SPEED_NEGOTIATION BIT(31)
#define CHANGED_SPEED_RECOVERY BIT(30)
#define ANY_LANE_RCV_SPEED_CHANGE BIT(29)
#define RXL0S_TO_RECOVERY BIT(28)
#define ANY_DET_EIEOS_TS BIT(27)
#define DIRECTED_SPEED_CHANGE BIT(26)
#define ALL_PHY_RXELEIDLE BIT(25)
#define DL_RETRAIN BIT(24)
#define RCV_EIOS BIT(23)
#define ANY_CHANGE_PIPE_REQ BIT(22)
#define MAC_RATE32 (BIT(21) | BIT(20))
#define TRAIN_BIT_MAP1 (0xffu << 12)
#define MAC_RATE10 (BIT(11) | BIT(10))
#define DURATION_COUNTER (0xfu << 6)
#define LTSSM_STATE 0x3fu

#define REG_LTSSM_TRACER_OUTPUT_2 0x702a0
#define TXDERX (0xffffu << 16)
#define TRAIN_BIT_MAP2 0xffffu

/* UPSX4 peri ctrl: 0x6190000 */
#define REG_PERI_CTRL_0 0x0000
#define PERI_CTRL_0 0xe0000000
#define REG_PERI_COMBOPHY2_CTRL 0x0004
#define PERI_COMBOPHY2_CTRL 0x1e0000
#define REG_PERI_COMBPHY2_CFG0 0x0008
#define PERI_COMBPHY2_CFG0 0x9000
#define REG_PERI_COMBPHY2_CFG1 0x0010
#define PERI_COMBPHY2_CFG1 0x9000
#define REG_PERI_COMBPHY2_CFG2 0x0018
#define PERI_COMBPHY2_CFG2 0x9000
#define PERI_PCIE0_IO_CFG 0x20
#define PERI_PCIE0_IO_CFG_VAL 0x261
#define PCIE_L1SS_OR_DYNAMIC_MUX 0xa0
#define PCIE_L1SS_OR_DYNAMIC_MUX_VAL 0x115360
#define REG_PERI_COMBPHY2_CFG3 0x0024
#define PERI_COMBPHY2_CFG3 0x9000
#define REG_UPS_CFG0 0x70
#define UPS_CFG0 0x5

#define COMBPHY2_MODE_SEL_MASK (0xfU << 28)
#define COMBPHY2_MODE_SEL_OFFSET 28
#define COMBPHY2_MODE_SEL_4 0xe
#define COMBPHY2_MODE_SEL_2 0x2
#define COMBPHY2_MODE_SEL_1 0x0

#define EQ_DEFAULT1 0X70
#define EQ_DEFAULT2 0X30
#define COMBPHY23_SEL_MASK (BIT(22) | BIT(23))
#define COMBPHY23_SEL_PCIE 0x0
#define COMBPHY22_SEL_MASK (BIT(20) | BIT(21))
#define COMBPHY22_SEL_PCIE 0x0
#define COMBPHY21_SEL_MASK (BIT(18) | BIT(19))
#define COMBPHY21_SEL_PCIE 0x0
#define COMBPHY20_SEL_MASK (BIT(16) | BIT(17))
#define COMBPHY20_SEL_PCIE 0x0
#define COMBPHY20_SHIFT 16
#define COMBPHY21_SHIFT 18
#define COMBPHY22_SHIFT 20
#define COMBPHY23_SHIFT 22
#define COMBPHY0_SEL_PCIE 0x0

#define PERI_COMBPHY2_TEST_O (0xffU << 24)
#define PERI_COMBPHY23_TEST_RST_N BIT(20)
#define PERI_COMBPHY22_TEST_RST_N BIT(19)
#define PERI_COMBPHY21_TEST_RST_N BIT(18)
#define PERI_COMBPHY20_TEST_RST_N BIT(17)
#define PERI_COMBPHY2_TEST_WRITE BIT(16)
#define PERI_COMBPHY2_TEST_I (0xff << 8)
#define PERI_COMBPHY2_TEST_ADDR 0xff

/* PCIe AP Registers - AP_IOB_TX_REG:0x6100000 */
#define REG_IOB_TX_INT_MSK0 0x800
#define IOB_TX_INT_MSK0 0x18
#define REG_IOB_TX_INT_MSK1 0x804
#define REG_IOB_TX_INT_MSK2 0x808
#define REG_IOB_TX_INT_MSK3 0x80c
#define REG_IOB_TX_INT_MSK4 0x810
#define REG_IOB_TX_INT_MSK5 0x814
#define IOB_TX_INT_MSK 0x0
#define REG_IOB_TX_INT_STATUS0 0x820
#define REG_IOB_TX_INT_STATUS1 0x824
#define REG_IOB_TX_INT_STATUS2 0x828
#define REG_IOB_TX_INT_STATUS3 0x82C
#define REG_IOB_TX_INT_STATUS4 0x830
#define REG_IOB_TX_INT_STATUS5 0x834
#define IOB_TX_INT_STATUS 0xffffffff

/* PCIe AP Registers - AP_IOB_RX_REG:0x6104000 */
#define REG_IOB_RX_INT_MSK 0x5700
#define IOB_RX_INT_MSK 0x0
#define REG_IOB_RX_INT_STATUS 0x5704
#define IOB_RX_INT_STATUS 0xffffffff
#define REG_IOB_RX_AML_WR_CTRL 0x5820
#define IOB_RX_AML_SAME_QWID 0x1

/* PCIe AP Registers - AP_GLOBAL_REG:0x6108000 */
#define REG_PCIE_ERR_MAPING 0x8000
#define PCIE_ERR_MAPPING(p) ((readl((p)) & (~(0xffff << 8))) | (0x1888 << 8))
#define PCIE_ECS_ERR_MAPING (0xf << 28)
#define PCIE_SPEC_ERR_MAPING_MSK 0x3f
#define PCIE_SPEC_ERR_MAPING 0x2a

/* PCIe AP Registers - AP irq source */
#define AP_IOB_RX_SOURCE BIT(2)
#define AP_IOB_TX_SOURCE BIT(3)
#define AP_TOP_SOURCE BIT(4)
#define AP_DMA_SOURCE BIT(5)
#define AP_INT_SOURCE BIT(7)

#define REG_PCIE_CE_ENA 0x8008
#define REG_PCIE_CE_MASK 0x800c
#define REG_PCIE_UNF_ENA 0x8010
#define REG_PCIE_UNF_MASK 0x8014
#define REG_PCIE_UF_ENA 0x8018
#define REG_PCIE_UF_MASK 0x801c
#define REG_PCIE_CE_STATUS 0x8020
#define REG_PCIE_UNF_STATUS 0x8028
#define REG_PCIE_UF_STATUS 0x8030
#define REG_PCIE_AP_NI_ENA 0x8100
#define REG_PCIE_AP_CE_ENA 0x8104
#define REG_PCIE_AP_UNF_ENA 0x8108
#define REG_PCIE_AP_UF_ENA 0x810c
#define REG_PCIE_SIG_SFW_CE_ENA 0x8130
#define REG_PCIE_SIG_OS_CE_ENA 0x8134
#define REG_PCIE_SIG_SFW_CE_MASK 0x8138
#define REG_PCIE_SIG_OS_CE_MASK 0x813c
#define PCIE_AP_ENA 0x1bc
#define REG_PCIE_CORE_CE_ENA 0x8164
#define REG_PCIE_CORE_UNF_ENA 0x8168
#define REG_PCIE_CORE_UF_ENA 0x816c
#define REG_PCIE_CORE_NI_ENA 0x8160
#define PCIE_CORE_ENA 0x1
#define PCIE_PORT0_ENABLE 0x1
#define PCIE_PORT0_ENABLE_MSK 0x0

#define REG_PCIE_AP_NI_MASK 0x8110
#define REG_PCIE_AP_CE_MASK 0x8114
#define REG_PCIE_AP_UNF_MASK 0x8118
#define REG_PCIE_AP_UF_MASK 0x811c
#define PCIE_AP_MASK 0x0
#define REG_PCIE_CORE_NI_MASK 0x8170
#define REG_PCIE_CORE_CE_MASK 0x8174
#define REG_PCIE_CORE_UNF_MASK 0x8178
#define REG_PCIE_CORE_UF_MASK 0x817c
#define PCIE_CORE_MASK 0x0

#define REG_RBD_INT_STATUS 0x8f58
#define REG_RCP_INT_STATUS 0x8e20
#define AP_INT_STATUS 0xffffffff

/*
 NI(NORMAL_INT)  interrupt status of AP source
 bit[9]: PMT.
 bit[8]: GLOBAL.
 bit[7]: INT.
 bit[6]: NVME.
 bit[5]: DMA.
 bit[4]: AP_TOP.
 bit[3]: IOB_TX.
 bit[2]: IOB_RX.
 bit[1]: APAT.
 bit[0]: RBA(ENGINE).
 1'b1:Set.
 1'b0:Clear.
 */
#define REG_PCIE_AP_NI_STATUS 0x8120
/* CE(ERR_COR) interrupt status of AP source */
#define REG_PCIE_AP_CE_STATUS 0x8124
/* UNF(ERR_NONFATAL)  interrupt status of AP source */
#define REG_PCIE_AP_UNF_STATUS 0x8128
/* UF(ERR_FATAL)  interrupt status of AP  source */
#define REG_PCIE_AP_UF_STATUS 0x812c

/*
 NI(NORMAL_INT)  interrupt status of CORE.
 1'b1:Set.
 1'b0:Clear.
 */
#define REG_PCIE_CORE_NI_STATUS 0x8180
/* CE(ERR_COR) interrupt status of CORE */
#define REG_PCIE_CORE_CE_STATUS 0x8184
/* UNF(ERR_NONFATAL)  interrupt status of CORE */
#define REG_PCIE_CORE_UNF_STATUS 0x8188
/* UF(ERR_FATAL)  interrupt status of CORE */
#define REG_PCIE_CORE_UF_STATUS 0x818c

/* PCIe AP Registers - AP_ENGINE_REG:0x610B000 */
#define REG_RBA_INTECC_MASK 0xb844
#define RBA_INTECC_MASK 0x0
#define REG_RBA_INTECC_STATUS 0xb848
#define RBA_INTECC_STATUS 0xffffffff

/* PCIe AP Registers - AP_INT_REG:0x610c000 */
#define REG_ECC_ERR_MASK 0xc608
#define ECC_ERR_MASK 0x0
#define REG_ABNORMAL_INT_MASK 0xc504
#define ABNORMAL_INT_MASK 0x0
#define REG_ECC_ERR_INT_SRC_STS 0xc604
#define REG_ABNORMAL_INT_STS 0xc500
#define AP_INT_STS 0xffffffff

/* PCIe AP Registers - AP_DMA_REG:0x6110000 */
#define REG_DMA_QUEUE_INT_MSK 0x12044
#define REG_DMA_QUEUE_ERR_INT_STS 0x12048
#define REG_DMA_QUEUE_ERR_INT_MSK 0x1204c
#define REG_DMA_EP_INT_MSK 0x10024
#define REG_DMA_EP_INT 0x10028
#define DMA_INT_MSK 0x0
#define REG_DMA_QUEUE_INT_STS 0x40

/* PCIe CORE Registers - TL_REG:0x6120000 */
#define TL_RX_CHECK_EN 0x20008
#define TL_RX_CHECK_EN_VAL 0x803010b
#define TL_PORT_IDLE_CTRL_STATUS 0x20028
#define PCIE_PORT_IDE_ST_OFFSET 19
#define PCIE_PORT_IDE_ST 0x1
#define WAIT_PCIE_PORT_IDLE_TIME 1000

#define REG_SYSTEM_ERR_OVERRIDE_CONTROL 0x204e4
#define SYSTEM_ERR_OVERRIDE_CONTROL_VAL 0xf
#define REG_TL_INT_MASK0 0x20574
#define REG_TL_INT_MASK1 0x20580
#define TL_INT_MASK0 0x0
#define TL_INT_MASK1 0x100
#define REG_TL_INT_STATUS0 0x2056c
#define REG_TL_INT_STATUS1 0x20570
#define TL_INT_STATUS 0xffffffff

/* PCIe CORE Registers - TL_CORE_REG:0x6130000 */
#define REG_PF_FLR_INT_MASK 0x30940
#define REG_TL_CORE_INT_MASK 0x30818
#define CORE_INT_MASK 0x0
#define REG_TL_CORE_INT_STATUS0 0x30824
#define REG_CFG_VPD_INT_STATUS 0x30800
#define REG_PF_FLR_INT_STATUS 0x30944
#define TL_CORE_INT_STATUS 0xffffffff
#define TL_DFX_PM_CORE_FUNC_EN 0x30a8c
#define TL_DFX_PM_CORE_FUNC_EN_VAL 0xc012

/* PCIe CORE Registers - TOP_REG:0x615c000 */
#define REG_APB_TIMEOUT_INT_MASK 0x5c004
#define REG_APB_TIMEOUT_INT_STATUS 0x5c008
#define APB_TIMEOUT_INT_MASK 0x1

/* PCIe CORE Registers - CORE_GLOBAL_CTRL_REG:0x615e000 */
#define REG_CORE_INT_NI_MSK_0 0x5e534
#define REG_CORE_INT_CE_MSK_0 0x5e554
#define REG_CORE_INT_NFE_MSK_0 0x5e574
#define REG_CORE_INT_FE_MSK_0 0x5e594
#define REG_CORE_INT_PORT_MASK 0x7
#define CORE_INT_MSK_0 0x0
#define REG_CORE_INT_NI_MSK_1 0x5e544
#define REG_CORE_INT_CE_MSK_1 0x5e564
#define REG_CORE_INT_NFE_MSK_1 0x5e584
#define REG_CORE_INT_FE_MSK_1 0x5e5a4
/* PCIe AP Registers - CORE irq source */
#define CORE_MAC_INT_SOURCE BIT(2)
#define CORE_DL_INT_SOURCE BIT(1)
#define CORE_TL_INT_SOURCE BIT(0)

/*
 hilink interrupt
 [19:18]:	hilinkn3 plloutoflock[1:0]
 [17:16]:	hilinkn3 lossofrefclk[1:0]
 [15]:	hilinkn3 hlk_int
 [14:13]:	hilinkn2 plloutoflock[1:0]
 [12:11]:	hilinkn2 lossofrefclk[1:0]
 [10]:	hilinkn2 hlk_int
 [9:8]:	hilinkn1 plloutoflock[1:0]
 [7:6]:	hilinkn1 lossofrefclk[1:0]
 [5]:		hilinkn1 hlk_int
 [4:3]:	hilinkn0 plloutoflock[1:0]
 [2:1]:	hilinkn0 lossofrefclk[1:0]
 [0]:		hilinkn0 hlk_int
 */
#define REG_HILINK_INT_STATUS 0x5e528
/*
 core normal interrupt status(can't be masked)(relate to register
 offset 0x53C)
 has interrupt:[23:0] = 1;
 no interrupt: [23:0] = 0
 */
#define REG_CORE_INT_NI_STATUS_0 0x5e538
/*
 core normal interrupt status(can't be masked)(relate to register
 offset 0x54C)
 has interrupt:[26:0] = 1;
 no interrupt: [26:0] = 0
 */
#define REG_CORE_INT_NI_STATUS_1 0x5e548
/*
 core correct error interrupt status(can't be masked)(relate to register
 offset 0x55C)
 has interrupt:[23:0] = 1;
 no interrupt: [23:0] = 0
 */
#define REG_CORE_INT_CE_STATUS_0 0x5e558
/*
 has interrupt:[26:0] = 1;
 no interrupt: [26:0] = 0
 */
#define REG_CORE_INT_CE_STATUS_1 0x5e568
/*
 core non-fata error interrupt status(can't be masked)(relate to register
 offset 0x57C)
 has interrupt:[23:0] = 1;
 no interrupt: [23:0] = 0
 */
#define REG_CORE_INT_NFE_STATUS_0 0x5e578
/*
 core non-fata error interrupt status(can't be masked)(relate to register
 offset 0x58C)
 has interrupt:[26:0] = 1;
 no interrupt: [26:0] = 0
 */
#define REG_CORE_INT_NFE_STATUS_1 0x5e588
/*
 core fata error interrupt status(can't be masked)(relate to register
 offset 0x59C)
 has interrupt:[23:0] = 1;
 no interrupt: [23:0] = 0
 */
#define REG_CORE_INT_FE_STATUS_0 0x5e598
/*
 core fata error interrupt status(can't be masked)(relate to register
 offset 0x59C)
 has interrupt:[26:0] = 1;
 no interrupt: [26:0] = 0
 */
#define REG_CORE_INT_FE_STATUS_1 0x5e5a8

/* PCIe CORE Registers - MAC_REG:0x6170000 */
#define REG_MAC_REG_MAC_INT_MASK 0x70058
#define MAC_REG_MAC_INT_MASK 0x8C0000d
#define MAC_REG_MAC_LINK_DOWN_MASK BIT(1)
enum wing_pcie_region_type {
	WING_PCIE_REGION_UNKNOWN,
	WING_PCIE_REGION_INBOUND,
	WING_PCIE_REGION_OUTBOUND,
};

enum wing_pcie_device_mode {
	WING_PCIE_UNKNOWN_TYPE,
	WING_PCIE_EP_TYPE,
	WING_PCIE_LEG_EP_TYPE,
	WING_PCIE_RC_TYPE,
};

enum wing_pcie_as_type {
	WING_PCIE_AS_UNKNOWN,
	WING_PCIE_AS_MEM,
	WING_PCIE_AS_IO,
};

enum pcie_atu_type {
	PCIE_IO_ATU = 0,
	PCIE_MEMORY_ATU = 1,
};

struct wing_pcie_port {
	resource_size_t io_base;
	phys_addr_t io_bus_addr;
	u32 io_size;
	u64 mem_base;
	phys_addr_t mem_bus_addr;
	u32 mem_size;
	struct resource *cfg;
	struct resource *io;
	struct resource *mem;
	struct resource *busn;
	int irq;
	int msi_irq;
	struct irq_domain *irq_domain;
	struct irq_domain *msi_domain;
	unsigned long msi_data;
	DECLARE_BITMAP(msi_irq_in_use, MAX_MSI_IRQS);
};

struct wp_timing_sequence {
	/* PERST# active time, minimum 100us */
	u32 perst_time;
	/* after giving reference clk, some devices need wait extra time before
	 * enable ltssm, unit is ms */
	u32 wait_clk_stable;
	/* some devices need wait form link up to access config, unit is ms */
	u32 wait_access;
};

struct pcie_ep {
	struct pci_epc *epc;
	struct pcie_ep_ops *ops;
	phys_addr_t phys_base;
	size_t addr_size;
	size_t page_size;
	u8 bar_to_atu[6];
	phys_addr_t *outbound_addr;
	unsigned long *ib_window_map;
	unsigned long *ob_window_map;
	u32 num_ib_windows;
	u32 num_ob_windows;
};

struct pcie_ep_ops {
	void (*ep_init)(struct pcie_ep *ep);
	int (*raise_irq)(struct pcie_ep *ep, enum pci_epc_irq_type type,
			 u8 interrupt_num);
};

struct wp_gpio {
	/* for PERST# signal */
	int reset_gpio;
	enum of_gpio_flags reset_gpio_flags;
	bool reset_gpio_is_requested;
};

enum hiwing_pciec_mode { PCIE_EP, PCIE_RC, UNKNOWN_MODE };
enum link_speed { PCIE_GEN1, PCIE_GEN2, PCIE_GEN3 };
enum link_lanes { X1_LANE, X2_LANE };

struct wing_pcie {
	struct device *dev;

	enum hiwing_pciec_mode pciec_mode;

	void __iomem *peri_ctrl;
	void __iomem *controller;
	void __iomem *peri_crg;
	void __iomem *config;
	void __iomem *otpc_base;

	struct phy *phy;
	struct clk *clk;

	char *name;
	/* link speed, 0x1 is 2.5G, 0x2 is 5G, 0x3 is 8G */
	enum link_speed speed;
	enum link_lanes lanes;
	u32 pcie_preset;
	struct wp_gpio wp_gpio;

	int linkdown_irq;
	struct work_struct linkdown_work;
	int irq_msi;
	int irq_intx;
	int irq_eri;
	int irq_local;
	const struct wing_pcie_ops *ops;
	struct wp_timing_sequence t_seq;
	int root_busn;
	struct wing_pcie_port port;
	int irq_ni;
	struct pcie_ep ep;
};

struct wing_pcie_ops {
	u64 (*cpu_addr_fixup)(u64 cpu_addr);
	u32 (*read_dbi)(struct wing_pcie *pcie, void __iomem *base, u32 reg,
			size_t size);
	void (*write_dbi)(struct wing_pcie *pcie, void __iomem *base, u32 reg,
			  size_t size, u32 val);
	int (*link_up)(struct wing_pcie *pcie);
	int (*start_link)(struct wing_pcie *pcie);
	void (*stop_link)(struct wing_pcie *pcie);
	void (*linkdown_dump)(struct wing_pcie *wp);
};

int wing_pcie_read(void __iomem *addr, size_t size, u32 *val);

int wing_pcie_write(void __iomem *addr, size_t size, u32 val);

static inline void wing_pcie_and(u32 data, void __iomem *addr)
{
	writel(readl(addr) & data, addr);
}

static inline void wing_pcie_or(u32 data, void __iomem *addr)
{
	writel(readl(addr) | data, addr);
}

static inline void wing_pcie_mask_or(void __iomem *addr, u32 mask, u32 shift,
				     u32 val)
{
	u32 reg = readl(addr);
	reg &= ~mask;
	reg |= (val << shift) & mask;
	writel(reg, addr);
}

int wing_pcie_link_up(struct wing_pcie *pcie);

int wing_pcie_get_driver_name(struct wing_pcie *wp, struct device *dev);

int wing_pcie_get_phy_and_clk(struct device *dev, struct wing_pcie *wp);

void __iomem *wing_pcie_map_resource(struct platform_device *pdev,
				     const char *name);

void wing_pcie_local_irq_enable(struct wing_pcie *wp);

int wing_pcie_clk_phy_init(struct wing_pcie *wp);

int wing_pcie_clk_phy_deinit(struct wing_pcie *wp);

void __iomem *wing_pcie_inbound_offset(const struct wing_pcie *pci, int index);

void __iomem *wing_pcie_outbound_offset(const struct wing_pcie *pci, int index);

int wing_pcie_prog_inbound_atu(const struct wing_pcie *pci, int index, int bar,
			       u64 cpu_addr, u32 bar_size,
			       enum wing_pcie_as_type as_type);

void wing_pcie_prog_outbound_atu(const struct wing_pcie *pci, int index,
				 int type, u64 cpu_addr, u64 pci_addr,
				 u32 size);

void wing_pcie_limit_speed(const struct wing_pcie *wp);

void wing_pcie_init_linkdown_monitor(struct platform_device *pdev,
				     struct wing_pcie *wp);

void wing_pcie_init_driver(struct platform_driver *drv);

void wing_pcie_linkdown_work_handler(struct work_struct *work);

void wing_pcie_aer_irq_handler(struct wing_pcie *wp);

void wing_pcie_ni_irq_handler(struct wing_pcie *wp);

void ltssm_trace_dump(struct wing_pcie *wp);

#define to_wing_pcie_from_ep(endpoint)                                         \
	container_of((endpoint), struct wing_pcie, ep)

#define reg_setbits(addr, pos, bits, val)                                      \
	writel((readl(addr) &                                                  \
		(~((((unsigned int)1 << (bits)) - 1) << (pos)))) |             \
		       ((unsigned int)((val) &                                 \
				       (((unsigned int)1 << (bits)) - 1))      \
			<< (pos)),                                             \
	       (addr))

#define reg_getbits(addr, pos, bits)                                           \
	((readl(addr) & (~((((unsigned int)1 << (bits)) - 1) << (pos)))) >>    \
	 (pos))

#define reg_set(addr, val) writel(val, addr)

#define BITWIDTH1 1
#define BITWIDTH2 2
#define BITWIDTH3 3
#define BITWIDTH4 4
#define BITWIDTH5 5
#define BITWIDTH6 6
#define BITWIDTH7 7
#define BITWIDTH8 8
#define BITWIDTH9 9
#define BITWIDTH10 10
#define BITWIDTH11 11
#define BITWIDTH12 12
#define BITWIDTH13 13
#define BITWIDTH14 14
#define BITWIDTH15 15
#define BITWIDTH16 16
#define BITWIDTH17 17
#define BITWIDTH18 18
#define BITWIDTH19 19
#define BITWIDTH20 20
#define BITWIDTH21 21
#define BITWIDTH22 22
#define BITWIDTH23 23
#define BITWIDTH24 24
#define BITWIDTH25 25
#define BITWIDTH26 26
#define BITWIDTH27 27
#define BITWIDTH28 28
#define BITWIDTH29 29
#define BITWIDTH30 30
#define BITWIDTH31 31

void wing_pcie_setup_irq_mask(struct wing_pcie *wp);

#define reg_get(addr) readl(addr)

#endif /* PCIE_WING_H */
