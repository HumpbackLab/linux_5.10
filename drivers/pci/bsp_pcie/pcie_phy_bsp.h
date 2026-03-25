/*
 * Copyright (c) HiSilicon (Shanghai) Tech. Co., Ltd. 2001-2025. All rights reserved.
 * Create: 2025-03-03
 */
#ifndef __PCIE_H__
#define __PCIE_H__

#define EDA_DELAY_TIME_100US                    (100)
#define LOOP_300                                (300)

#define DL_UP_INT_STATUS_OFF                    (18)
#define TX1_CLK_FROM_PLLB_OFF                   (16)
#define TX0_CLK_FROM_PLLB_OFF                   (12)
#define TX1_CLK_GATING_OPEN_OFF                 (6)
#define TX0_CLK_GATING_OPEN_OFF                 (5)
#define MCU_CLK_EN_OFF                          (3)
#define SWITCH_ROM_OFF                          (2)

#define H10CC_CTRL7                             (REG_AHB_MISC_BASE + 0x384)
#define PCIE_INIT_STATUS                        (0x2018)

#define CFG_ROM0                                (REG_AHB_MISC_BASE + 0x0368)
#define PMA_APB_MODE                            (REG_AHB_MISC_BASE + 0x0370)
#define PMA_A2D_ISO_ENB                         (REG_AHB_MISC_BASE + 0x0380)
#define AHB_ECO_REG0                            (REG_AHB_MISC_BASE + 0x2000)

#define PCIE_CTL_CLK_ADDR1	                (REG_BASE_CRG + 0x3A48)
#define PCIE_CTL_CLK_ADDR2	                (REG_BASE_CRG + 0x3A4C)
#define PCIE_CTL_UNRESET_ADDR	                (REG_BASE_CRG + 0x3A50)
#define PMA_BASE_ADDR	                        (REG_BASE_CRG + 0x3A58)

#define H10CC_ADDR	                        0x10340000

#define SRAM0_ADDR_BEGIN                        (H10CC_ADDR + 0x6000)
#define SRAM0_SIZE                              0x5800
#define SRAM1_ADDR_BEGIN                        (SRAM0_ADDR_BEGIN + SRAM0_SIZE)
#define SRAM1_SIZE                              0x800
#define SRAM_SIZE_24K                           (SRAM0_SIZE + SRAM1_SIZE)

#define H10CC_SELFBOOT_TRIM1	                0x0034
#define H10CC_SELFBOOT_TRIM2_LOW	        0x0140
#define H10CC_SELFBOOT_TRIM2_HIGH	        0x0148

#define PIPE_PD_ADDR                            (H10CC_ADDR + 0x003C)
#define PIPE_PD_PIN_EN_ADDR                     (H10CC_ADDR + 0x0034)
#define TOP_FSM_OPERATE_ADD                     (H10CC_ADDR + 0x0018)
#define MCU_CLK_EN                              (H10CC_ADDR + 0x0070)
#define H10CC_EFUSE_ADDR0                       (H10CC_ADDR + 0xBFE0)
#define H10CC_EFUSE_ADDR1                       (H10CC_ADDR + 0xBFEC)
#define H10CC_EFUSE_ADDR2                       (H10CC_ADDR + 0xBFF4)
#define H10CC_EFUSE_ADDR3                       (H10CC_ADDR + 0xBFF8)
#define TOP_FSM_START                           (H10CC_ADDR + 0x000C)
#define TOP_FSM_DONE                            (H10CC_ADDR + 0x001C)
#define TOP_FSM_DONE_API                        (H10CC_ADDR + 0xBF58)
#define API_CAL_ST                              (H10CC_ADDR + 0xBF68)

#define PCIE_PORT_CE_ENA                        (0x8000 + 0x8)
#define PCIE_PORT_UNF_ENA                       (0x8000 + 0x10)
#define PCIE_PORT_UF_ENA                        (0x8000 + 0x18)
#define CORE_INT_NI_MSK                         (0x05E000 + 0x534)
#define CORE_INT_CE_MSK                         (0x05E000 + 0x554)
#define CORE_INT_NFE_MSK                        (0x05E000 + 0x574)
#define CORE_INT_FE_MSK                         (0x05E000 + 0x594)
#define SYSTEM_ERR_OVERRIDE_CONTROL             (0x20000)
#define CORE_GLOBAL_CTRL_REG_PORT_EN            (0x05E000 + 0x400)

#define PCIE_CORE_PHY_COM_SFT_RST               (0x05E000 + 0x18)
#define CORE_GLB_MISC_0                         (0x05E000 + 0x700)
#define TURBO_SIM_SEL                           (0x05E000 + 0x408)
#define PCS_SOFT_REST                           (0x05E000 + 0xC)
#define PCIE_CORE_TL_COM_SFT_RST                (0x05E000 + 0x14)
#define PORT_RESET                              (0x05E000+0x0)

#define AP_AXI_SYN_RST                          (0x8000+0x814)
#define AP_APB_SYN_RST                          (0x8000+0x810)

#define GLB_PCIEC_MODE_SEL                      (0x05E000 + 0x434)
#define PCIE_PORT_IDLE_ST                       (0x20000 + 0x28)
#define MAC_REG_MAC_INT_STATUS                  (0x70000 + 0x54)
#define DL_DLCMSM_STATE                         (0x60000 + 0x58)
#define DL_INT_STATUS                           (0x60000 + 0x88)
#define LANE_INTR_STATUS0                       (0x5A000 + 0x1000 + 0x4C)
#define LANE_INTR_STATUS1                       (0x5A000 + 0x1000 + 0x80 + 0x4C)
#define TL_INT_STATUS0                          (0x20000 + 0x56C)
#define TL_INT_STATUS1                          (0x20000 + 0x570)
#define CORE_INT_NI_STATUS                      (0x05E000 + 0x538)
#define CORE_INT_CE_STATUS                      (0x05E000 + 0x558)
#define CORE_INT_NFE_STATUS_0                   (0x05E000 + 0x578)
#define CORE_INT_FE_STATUS_0                    (0x05E000 + 0x598)
#define AP_PORT_EN                              (0x8000 + 0x800)
#define PORT_SFT_RST                            (0x05E000)
#define PHY_RESET                               (0x05E000 + 0x4)
#define PCS_LANE_SFT_RST                        (0x05E000 + 0xC)
#define AP_CAP_TL_REG_RST                       (0x8000 + 0x828)
#define AP_CFGSPACE_RST                         (0x8000 + 0x820)

#define M_PCS_IN15_CFG0                         (0x5B000 + 0x008)
#define M_PCS_IN15_CFG1                         (0x5B000 + 0x80 + 0x008)

#define SDS_CFG_REG_LANE_NUM0                   (0x5B000 + 0x10)
#define SDS_CFG_REG_LANE_NUM1                   (0x5B000 + 0x80 + 0x10)

#define POWER_CHANGE_1US                        (0x5A000 + 0x004)
#define RATE_TIME_OUT                           (0x5A000 + 0x040)
#define PCS_TIMER_CFG                           (0x5A000 + 0x480)
#define PCS_LOW_PWR_CTRL                        (0x5A000 + 0x4B8)
#define MAC_CDC_DPTX_FIFO_THRES                 (0x5E000 + 0x704)
#define MAC_LANE_NUM_WAIT_TIMER                 (0x70000 + 0x2C8)
#define MAC_LANE_NUM_ACC_TIMER                  (0x70000+0x2CC)

#define MAC_REG_USE_FIX_CORE_CLK_EN             (0x70000 + 0x4EC)
#define MAC_ENTER_LPBK_DISABLE                  (0x70000 + 0x2EC)

#define MAC_REQ_EIOS_TO_ELEIDLE_DELAY           (0x70000)
#define MAC_REG_PIPE_MODE_SEL                   (0x70000 + 0x508)
#define MAC_POWERDOWN_VALUE                     (0x70000 + 0x528)
#define MAC_TARGET_LINK_WIDTH                   (0x70000 + 0x534)
#define MAC_LTSSM_CRTL_INFER_ELECIDLE           (0x70000 + 0x2D8)
#define MAC_RCV_EIOS_TO_ELEIDLE_DLY             (0x70000 + 0x57C)
#define MAC_DEEMPH                              (0x070000 + 0x044)

#define HOST_DEVICE_SEL                         (0x60000 + 0xC00)

#define AP_SUB_ICG_EN                           (0x8000 + 0x85C)
#define DLPHY_PMT_ICG_EN_CTRL                   (0x5E000 + 0x768)
#define TL_ICG_SW_CTRL                          (0x3E000 + 0x140)
#define DFX_ICG_CTRL                            (0x60000 + 0x2C8)
#define MAC_ICG_EN_CTRL                         (0x70000 + 0x4f4)
#define PCS_GLB_ICG_EN                          (0x5A000 + 0x4B0)
#define PCS_LOW_PWR_CTRL                        (0x5A000 + 0x4B8)

#define AP_1US_TIMER_THRSH                      (0x008000+0x7FC)
#define CAPABILITY2                             (0x40000+0x06C)
#define DEVICE_CAPBILITY                        (0x40000+0x044)
#define L1PM_CAP_HEADER                         (0x040000+0x3C0)
#define PFN_TLRX_ERR_FILT                       (0x31000+0x070)

#define PCIE_LINK_DOWN_RST_EN                   (0x05E000 + 0x75C)
#define PCIE_LINK_DOWN_CLR_PORT_EN              (0x05E000 + 0x760)

#define TL_RX_MSI_ADDR_WINDOW_L                 (0x30000 + 0x514)
#define TL_RX_MSI_ADDR_WINDOW_H                 (0x30000 + 0x518)

#define EP_LINK_CAPBILITY                       (0x40000 + 0x04c)
#define EP_DEVICE_CAPABILITY                    (0x40000 + 0x064)
#define EP_DEVICE_CTRL2                         (0x40000 + 0x068)
#define EP_LINK_CAPABILITY2                     (0x40000 + 0x06c)
#define GEN2_DEEMPH                             (0x40000 + 0x70)
#define EPF_SRIOV_CAP                           (0x40000 + 0x204)
#define EPF_SRIOV_CTRL                          (0x40000 + 0x208)
#define EPF_ATS_CAP_CTRL                        (0x40000 + 0x264)
#define EPF_PME_CAP_HEADER                      (0x40000 + 0x0B0)
#define EP_LINK_CONTROL3_REGISTER               (0x40000 + 0x314)
#define EP_DL_FEATURE_CAP_REG04                 (0x40000 + 0x704)
#define EP_ADVACD_CAP_CTRL                      (0x40000 + 0x118)
#define TL_CFGSPACE_SEL                         (0x31000 + 0x004)
#define ACS_CAP_0X00                            (0x40000 + 0x630)
#define UNCR_ERR_MASK                           (0x40000 + 0x108)
#define LINK_CONTROL3_REGISTER                  (0x41000 + 0x31c)
#define TL_CFG_HCK_EN                           (0x20000 + 0x4E8)

#define DL_HOST_DEVICE_SEL                      (0x60000 + 0xC00)
#define INIT_FC_SEND_EN                         (0x60000 + 0x0DC)

#define DMA_QUEUE_SQ_TAIL_PTR                   (0x10000 + 0x2000 + 0x00C)
#define DMA_QUEUE_CQ_HEAD_PTR                   (0x10000 + 0x2000 + 0x01C)
#define DMA_QUEUE_CTRL0                         (0x10000 + 0x2000 + 0x020)
#define DMA_QUEUE_CTRL1                         (0x10000 + 0x2000 + 0x024)
#define DMA_QUEUE_FSM_STS                       (0x10000 + 0x2000 + 0x030)

#define MAC_CDC_DPTX_FIFO_THRES                 (0x5E000 + 0x704)
#define MAC_REG_EQ_FIX_LP_TX_PRESET             (0x70000 + 0x09C)
#define MAC_REG_EQ_PHASE23_TIMEOUT_VAL          (0x70000 + 0x30)
#define MAC_REG_WAIT_LINK_NUM_TIMER             (0x70000 + 0xCC)
#define MAC_REG_ADJ_HILINK_MODE_EN              (0x70000 + 0x0A0)
#define MAC_WAIT_LANE_NUM_TIMER                 (0x70000 + 0x2C4)
#define MAC_LANE_NUM_WAIT_TIMER                 (0x70000 + 0x2C8)
#define MAC_LANE_NUM_ACC_TIMER                  (0x70000+0x2CC)

#define MAC_REG_USE_FIX_CORE_CLK_EN             (0x70000 + 0x4EC)
#define MAC_ENTER_LPBK_DISABLE                  (0x70000 + 0x2EC)

#define MAC_REQ_EIOS_TO_ELEIDLE_DELAY           (0x70000)
#define MAC_REG_PIPE_MODE_SEL                   (0x70000 + 0x508)
#define MAC_POWERDOWN_VALUE                     (0x70000 + 0x528)
#define MAC_TARGET_LINK_WIDTH                   (0x70000 + 0x534)
#define MAC_LTSSM_CRTL_INFER_ELECIDLE           (0x70000 + 0x2D8)
#define MAC_RCV_EIOS_TO_ELEIDLE_DLY             (0x70000 + 0x57C)
#define MAC_DEEMPH                              (0x070000 + 0x044)

#define SET_AP_PORT_EN                              0x1
#define SET_AP_APB_SYN_RST 0x0
#define SET_AP_AXI_SYN_RST 0x0

#endif
