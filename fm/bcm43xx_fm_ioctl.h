/*
 * Samsung FM radio API for the Broadcom BCM43xx combo chip.
 *
 * Must stay in sync with the kernel header
 * kernel/samsung/exynos7870/drivers/media/radio/bcm43xx_fm/bcm43xx_fm_ioctl.h
 */
#ifndef _BCM43XX_FM_IOCTL_H
#define _BCM43XX_FM_IOCTL_H

#include <stdint.h>
#include <sys/ioctl.h>

#define BCMFM_IOC_MAGIC		0xBC
#define BCMFM_IOC_MAXNR		12

struct bcmfm_seek {
	uint32_t freq_khz;
	int32_t up;
};

struct bcmfm_rds_data {
	uint32_t status;
	uint8_t data[16];
};

struct bcmfm_chip_name {
	char name[64];
};

#define BCMFM_IOC_POWER_UP	_IO(BCMFM_IOC_MAGIC, 0)
#define BCMFM_IOC_POWER_DOWN	_IO(BCMFM_IOC_MAGIC, 1)
#define BCMFM_IOC_SET_BAND	_IOW(BCMFM_IOC_MAGIC, 2, int)
#define BCMFM_IOC_SET_FREQ	_IOW(BCMFM_IOC_MAGIC, 3, uint32_t)
#define BCMFM_IOC_GET_FREQ	_IOR(BCMFM_IOC_MAGIC, 4, uint32_t)
#define BCMFM_IOC_SEEK		_IOWR(BCMFM_IOC_MAGIC, 5, struct bcmfm_seek)
#define BCMFM_IOC_GET_RSSI	_IOR(BCMFM_IOC_MAGIC, 6, int)
#define BCMFM_IOC_GET_SNR	_IOR(BCMFM_IOC_MAGIC, 7, int)
#define BCMFM_IOC_SET_MUTE	_IOW(BCMFM_IOC_MAGIC, 8, int)
#define BCMFM_IOC_SET_VOLUME	_IOW(BCMFM_IOC_MAGIC, 9, uint8_t)
#define BCMFM_IOC_RDS_ENABLE	_IOW(BCMFM_IOC_MAGIC, 10, int)
#define BCMFM_IOC_RDS_READ	_IOR(BCMFM_IOC_MAGIC, 11, struct bcmfm_rds_data)
#define BCMFM_IOC_GET_CHIP_NAME	_IOR(BCMFM_IOC_MAGIC, 12, struct bcmfm_chip_name)

#endif /* _BCM43XX_FM_IOCTL_H */
