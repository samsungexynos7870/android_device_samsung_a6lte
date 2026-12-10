/*
 * Broadcom BCM4345C5 FM radio backend for the LineageOS FMRadio
 * application, using the kernel /dev/radio0 FM radio API.
 *
 * The kernel driver owns the combo-chip UART and performs the HCI FM
 * protocol, so this file only translates the FMRadio callback table into
 * ioctls.
 *
 * Copyright (C) 2014 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "fmr.h"
#include "bcm43xx_fm_ioctl.h"

#define BCMFM_DEV_PATH      "/dev/radio0"
#define BCMFM_CHIP_ID       0x4356
#define BCMFM_VALID_RSSI    (-103)

static int bcmfm_open_dev(const char *pname, int *fd)
{
    (void)pname;

    if (fd == NULL)
        return -ERR_INVALID_PARA;

    *fd = open(BCMFM_DEV_PATH, O_RDWR);
    if (*fd < 0) {
        LOGE("%s: open(%s): %s", __func__, BCMFM_DEV_PATH, strerror(errno));
        return -1;
    }

    return 0;
}

static int bcmfm_close_dev(int fd)
{
    return close(fd);
}

static int bcmfm_pwr_up(int fd, int band, int freq)
{
    uint32_t khz;
    int ret;

    ret = ioctl(fd, BCMFM_IOC_POWER_UP);
    if (ret < 0) {
        LOGE("%s: power up: %s", __func__, strerror(errno));
        return -1;
    }

    ret = ioctl(fd, BCMFM_IOC_SET_BAND, &band);
    if (ret < 0) {
        LOGE("%s: set band: %s", __func__, strerror(errno));
        ioctl(fd, BCMFM_IOC_POWER_DOWN);
        return -1;
    }

    if (freq > 0) {
        khz = (uint32_t)freq * 100;
        ret = ioctl(fd, BCMFM_IOC_SET_FREQ, &khz);
        if (ret < 0) {
            LOGE("%s: tune %u kHz: %s", __func__, khz, strerror(errno));
            ioctl(fd, BCMFM_IOC_POWER_DOWN);
            return -1;
        }
    }

    return 0;
}

static int bcmfm_pwr_down(int fd, int type)
{
    (void)type;
    return ioctl(fd, BCMFM_IOC_POWER_DOWN);
}

static int bcmfm_tune(int fd, int freq, int band)
{
    uint32_t khz = (uint32_t)freq * 100;

    (void)band;
    return ioctl(fd, BCMFM_IOC_SET_FREQ, &khz);
}

static int bcmfm_seek(int fd, int *freq, int band, int dir, int lev)
{
    struct bcmfm_seek seek;

    (void)band;
    (void)lev;

    if (freq == NULL)
        return -ERR_INVALID_PARA;

    seek.freq_khz = (*freq > 0) ? (uint32_t)(*freq * 100) : 0;
    seek.up = dir ? 1 : 0;

    if (ioctl(fd, BCMFM_IOC_SEEK, &seek) < 0)
        return -1;

    *freq = (int)(seek.freq_khz / 100);
    return 0;
}

static int bcmfm_set_mute(int fd, int mute)
{
    return ioctl(fd, BCMFM_IOC_SET_MUTE, &mute);
}

static int bcmfm_is_rdsrx_support(int fd, int *supt)
{
    (void)fd;

    if (supt == NULL)
        return -ERR_INVALID_PARA;

    *supt = 1;
    return 0;
}

static int bcmfm_turn_on_off_rds(int fd, int onoff)
{
    int on = (onoff == FMR_RDS_ON);

    return ioctl(fd, BCMFM_IOC_RDS_ENABLE, &on);
}

static int bcmfm_get_chip_id(int fd, int *chipid)
{
    (void)fd;

    if (chipid == NULL)
        return -ERR_INVALID_PARA;

    *chipid = BCMFM_CHIP_ID;
    return 0;
}

static int bcmfm_read_rds_data(int fd, RDSData_Struct *rds, uint16_t *rds_status)
{
    (void)fd;
    (void)rds;

    if (rds_status == NULL)
        return -ERR_INVALID_PARA;

    *rds_status = 0;
    return 0;
}

static int bcmfm_get_ps(int fd, RDSData_Struct *rds, uint8_t **ps, int *ps_len)
{
    (void)fd;
    (void)rds;
    (void)ps;
    (void)ps_len;
    return -1;
}

static int bcmfm_get_rt(int fd, RDSData_Struct *rds, uint8_t **rt, int *rt_len)
{
    (void)fd;
    (void)rds;
    (void)rt;
    (void)rt_len;
    return -1;
}

static int bcmfm_active_af(int fd, RDSData_Struct *rds, int band,
                           uint16_t cur_freq, uint16_t *ret_freq)
{
    (void)fd;
    (void)rds;
    (void)band;
    (void)cur_freq;
    (void)ret_freq;
    return -1;
}

static int bcmfm_ana_switch(int fd, int antenna)
{
    (void)fd;
    (void)antenna;
    return 0;
}

static int bcmfm_soft_mute_tune(int fd, fm_softmute_tune_t *para)
{
    int rssi = -128;
    int snr = 0;
    uint32_t khz;

    if (para == NULL)
        return -ERR_INVALID_PARA;

    /* para->freq is in 10 kHz units; the kernel ioctl takes kHz. */
    khz = (uint32_t)para->freq * 10;
    if (ioctl(fd, BCMFM_IOC_SET_FREQ, &khz) < 0) {
        LOGE("%s: tune %u kHz: %s", __func__, khz, strerror(errno));
        return -1;
    }

    if (ioctl(fd, BCMFM_IOC_GET_RSSI, &rssi) < 0)
        return -1;
    (void)ioctl(fd, BCMFM_IOC_GET_SNR, &snr);

    para->rssi = rssi;
    para->valid = (rssi > BCMFM_VALID_RSSI) ? fm_true : fm_false;
    return 0;
}

static int bcmfm_desense_check(int fd, int freq, int rssi)
{
    (void)fd;
    (void)freq;
    (void)rssi;
    return 0;
}

static int bcmfm_pre_search(int fd)
{
    int mute = 1;

    ioctl(fd, BCMFM_IOC_SET_MUTE, &mute);
    return 0;
}

static int bcmfm_restore_search(int fd)
{
    int mute = 0;

    ioctl(fd, BCMFM_IOC_SET_MUTE, &mute);
    return 0;
}

void FM_interface_init(struct fm_cbk_tbl *cbk_tbl)
{
    if (cbk_tbl == NULL)
        return;

    memset(cbk_tbl, 0, sizeof(*cbk_tbl));
    cbk_tbl->open_dev = bcmfm_open_dev;
    cbk_tbl->close_dev = bcmfm_close_dev;
    cbk_tbl->pwr_up = bcmfm_pwr_up;
    cbk_tbl->pwr_down = bcmfm_pwr_down;
    cbk_tbl->seek = bcmfm_seek;
    cbk_tbl->tune = bcmfm_tune;
    cbk_tbl->set_mute = bcmfm_set_mute;
    cbk_tbl->is_rdsrx_support = bcmfm_is_rdsrx_support;
    cbk_tbl->turn_on_off_rds = bcmfm_turn_on_off_rds;
    cbk_tbl->get_chip_id = bcmfm_get_chip_id;
    cbk_tbl->read_rds_data = bcmfm_read_rds_data;
    cbk_tbl->get_ps = bcmfm_get_ps;
    cbk_tbl->get_rt = bcmfm_get_rt;
    cbk_tbl->active_af = bcmfm_active_af;
    cbk_tbl->ana_switch = bcmfm_ana_switch;
    cbk_tbl->soft_mute_tune = bcmfm_soft_mute_tune;
    cbk_tbl->desense_check = bcmfm_desense_check;
    cbk_tbl->pre_search = bcmfm_pre_search;
    cbk_tbl->restore_search = bcmfm_restore_search;
}
