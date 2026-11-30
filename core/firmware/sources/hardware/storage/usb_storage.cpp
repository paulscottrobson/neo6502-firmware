// ***************************************************************************************
// ***************************************************************************************
//
//      Name :      usb_storage.cpp
//      Author :    Veselin Sladkov
//      Date :      20th November 2023
//      Reviewed :  No
//      Purpose :   USB MSC Storage / FATFS link from Apple/Oric emulators.
//
// ***************************************************************************************
// ***************************************************************************************

#include "common.h"
#include <inttypes.h>
#include "tusb.h"
#include "ff.h"
#include "diskio.h"

//
//      FatFs drives (0: .. FF_VOLUMES-1:) are allocated to USB devices as they are mounted.
//      USB device addresses go up to CFG_TUH_DEVICE_MAX+CFG_TUH_HUB, so they cannot be
//      used as the drive number / array index directly.
//
static FATFS msc_fatfs_volumes[FF_VOLUMES];
static volatile bool msc_volume_busy[FF_VOLUMES];
static volatile bool msc_volume_ok[FF_VOLUMES];                                 // Last transfer succeeded
static uint8_t msc_volume_dev_addr[FF_VOLUMES];                                 // USB device on each drive, 0 = free
static scsi_inquiry_resp_t msc_inquiry_resp;
bool msc_inquiry_complete = false;

// ***************************************************************************************
//
//                                  Storage initialise
//
// ***************************************************************************************

void STOInitialise(void) {
}

// ***************************************************************************************
//
//    Wait for USB to 'settle' ; not quite sure why this is required, time to process 
//    USB Messages ?
//
// ***************************************************************************************

void STOSynchronise(void) {
    CONWriteString("USB Storage\r");
    uint16_t timeOut = 2000;
    while (!msc_inquiry_complete && timeOut > 0) {
        KBDSync();
        sleep_us(1000);
        timeOut--;
    }
}

// ***************************************************************************************
//
//                              USB Key found, initialised.
//
// ***************************************************************************************

bool inquiry_complete_cb(uint8_t dev_addr, tuh_msc_complete_data_t const *cb_data) {
    if (cb_data->csw->status != 0) {
        //CONWriteString("MSC SCSI inquiry failed\r\n");
        return false;
    }

    uint16_t vid, pid;
    tuh_vid_pid_get(dev_addr, &vid, &pid);
    CONWriteString("USB Key found %04x %04x\r",vid,pid);

    int vol = -1;                                                               // Find a free drive.
    for (int i = 0;i < FF_VOLUMES && vol < 0;i++) {
        if (msc_volume_dev_addr[i] == 0) vol = i;
    }
    if (vol < 0) {
        CONWriteString("No free drive\r");
        return false;
    }
    msc_volume_dev_addr[vol] = dev_addr;                                        // Claim it before mounting (disk_ functions use it)
    char drive_path[3] = "0:";
    drive_path[0] += vol;
    FRESULT result = f_mount(&msc_fatfs_volumes[vol], drive_path, 1);
    if (result != FR_OK) {
        // CONWriteString("MSC filesystem mount failed\r\n");
        msc_volume_dev_addr[vol] = 0;
        return false;
    }

    char s[2];
    if (FR_OK != f_getcwd(s, 2)) {
        f_chdrive(drive_path);
        f_chdir("/");
    }

    msc_inquiry_complete = true;

    return true;
}

// ***************************************************************************************
//
//                              Mount and unmount devices
//
// ***************************************************************************************

void tuh_msc_mount_cb(uint8_t dev_addr) {
    uint8_t const lun = 0;
    //CONWriteString("MSC mounted, inquiring\r\n");
    tuh_msc_inquiry(dev_addr, lun, &msc_inquiry_resp, inquiry_complete_cb, 0);
}

void tuh_msc_umount_cb(uint8_t dev_addr) {
    for (int vol = 0;vol < FF_VOLUMES;vol++) {
        if (msc_volume_dev_addr[vol] == dev_addr) {
            char drive_path[3] = "0:";
            drive_path[0] += vol;
            f_unmount(drive_path);
            msc_volume_dev_addr[vol] = 0;
            msc_volume_busy[vol] = false;                                       // Stop any wait for a transfer.
        }
    }
}

// ***************************************************************************************
//
//                                  sInterface to FATFS
//
// ***************************************************************************************

static void wait_for_disk_io(BYTE pdrv) {
    while (msc_volume_busy[pdrv] && tuh_msc_mounted(msc_volume_dev_addr[pdrv])) {  // Give up if unplugged.
        tuh_task();
    }
}

static bool disk_io_complete(uint8_t dev_addr, tuh_msc_complete_data_t const *cb_data) {
    BYTE pdrv = (BYTE)cb_data->user_arg;                                        // Drive passed as the user argument.
    msc_volume_ok[pdrv] = (cb_data->csw->status == 0);                          // Did the device report success ?
    msc_volume_busy[pdrv] = false;
    return true;
}

static DRESULT disk_transfer_result(BYTE pdrv, bool submitted) {
    if (!submitted) {                                                           // Could not even start the transfer.
        msc_volume_busy[pdrv] = false;
        return RES_ERROR;
    }
    wait_for_disk_io(pdrv);
    return (!msc_volume_busy[pdrv] && msc_volume_ok[pdrv]) ? RES_OK : RES_ERROR;
}

DSTATUS disk_status(BYTE pdrv) {
    if (pdrv >= FF_VOLUMES || msc_volume_dev_addr[pdrv] == 0) return STA_NODISK;
    return tuh_msc_mounted(msc_volume_dev_addr[pdrv]) ? 0 : STA_NODISK;
}

DSTATUS disk_initialize(BYTE pdrv) {
    (void)(pdrv);
    return 0;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv >= FF_VOLUMES) return RES_PARERR;
    uint8_t const dev_addr = msc_volume_dev_addr[pdrv];
    uint8_t const lun = 0;
    msc_volume_busy[pdrv] = true;msc_volume_ok[pdrv] = false;
    return disk_transfer_result(pdrv,
                tuh_msc_read10(dev_addr, lun, buff, sector, (uint16_t)count, disk_io_complete, pdrv));
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv >= FF_VOLUMES) return RES_PARERR;
    uint8_t const dev_addr = msc_volume_dev_addr[pdrv];
    uint8_t const lun = 0;
    msc_volume_busy[pdrv] = true;msc_volume_ok[pdrv] = false;
    return disk_transfer_result(pdrv,
                tuh_msc_write10(dev_addr, lun, buff, sector, (uint16_t)count, disk_io_complete, pdrv));
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff) {
    if (pdrv >= FF_VOLUMES) return RES_PARERR;
    uint8_t const dev_addr = msc_volume_dev_addr[pdrv];
    uint8_t const lun = 0;
    switch (cmd) {
        case CTRL_SYNC:
            return RES_OK;
        case GET_SECTOR_COUNT:
            *((LBA_t *)buff) = (LBA_t)tuh_msc_get_block_count(dev_addr, lun);  // Was cast to WORD (16 bits).
            return RES_OK;
        case GET_SECTOR_SIZE:
            *((WORD *)buff) = (WORD)tuh_msc_get_block_size(dev_addr, lun);
            return RES_OK;
        case GET_BLOCK_SIZE:
            *((DWORD *)buff) = 1;  // 1 sector
            return RES_OK;
        default:
            return RES_PARERR;
    }
}

// ***************************************************************************************
//
//      Date        Revision
//      ====        ========
//      30-11-26    Drives allocated per device (dev_addr overran arrays/FF_VOLUMES),
//                  transfer errors reported, no hang if unplugged, sector count not truncated.
//
// ***************************************************************************************
