/*
 * isp_tune - Simple ISP tuning tool for OV5647 on LicheeRV Nano
 * Adjusts saturation, white balance, exposure while sensor_test is running.
 *
 * Usage:
 *   isp_tune info
 *   isp_tune saturation <0-255>
 *   isp_tune wb <rgain> <bgain>     (1024 = 1x)
 *   isp_tune exposure <time_us> <again> <dgain>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#include "cvi_type.h"
#include <linux/cvi_defines.h>
#include "cvi_comm_isp.h"
#include "cvi_comm_3a.h"
#include "cvi_isp.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "cvi_sys.h"

#define PIPE 0

static void usage(void)
{
	printf("isp_tune - ISP parameter control\n\n");
	printf("Usage:\n");
	printf("  isp_tune info\n");
	printf("  isp_tune saturation <0-255>\n");
	printf("  isp_tune wb <rgain> <bgain>        (1024=1x)\n");
	printf("  isp_tune exposure <time_us> <again> <dgain>  (gain: 1024=1x)\n");
	printf("  isp_tune ae_auto                   (switch to auto exposure)\n");
	printf("  isp_tune wb_auto                   (switch to auto white balance)\n");
}

static int cmd_info(void)
{
	ISP_EXP_INFO_S expInfo;
	ISP_SATURATION_ATTR_S satAttr;
	ISP_WB_ATTR_S wbAttr;

	if (CVI_ISP_QueryExposureInfo(PIPE, &expInfo) == 0) {
		printf("[Exposure]\n");
		printf("  ExpTime:   %u us\n", expInfo.u32ExpTime);
		printf("  AGain:     %u (1024=1x)\n", expInfo.u32AGain);
		printf("  DGain:     %u (1024=1x)\n", expInfo.u32DGain);
		printf("  ISPDGain:  %u (1024=1x)\n", expInfo.u32ISPDGain);
		printf("  ISO:       %u\n", expInfo.u32ISO);
	} else {
		printf("[Exposure] query failed\n");
	}

	if (CVI_ISP_GetSaturationAttr(PIPE, &satAttr) == 0) {
		printf("[Saturation]\n");
		printf("  OpType:    %s\n", satAttr.enOpType == OP_TYPE_MANUAL ? "MANUAL" : "AUTO");
		printf("  Manual:    %u\n", satAttr.stManual.Saturation);
	} else {
		printf("[Saturation] query failed\n");
	}

	if (CVI_ISP_GetWBAttr(PIPE, &wbAttr) == 0) {
		printf("[WhiteBalance]\n");
		printf("  OpType:    %s\n", wbAttr.enOpType == OP_TYPE_MANUAL ? "MANUAL" : "AUTO");
		printf("  RGain:     %u\n", wbAttr.stManual.u16Rgain);
		printf("  GGain:     %u\n", wbAttr.stManual.u16Grgain);
		printf("  BGain:     %u\n", wbAttr.stManual.u16Bgain);
	} else {
		printf("[WhiteBalance] query failed\n");
	}

	return 0;
}

static int cmd_saturation(int val)
{
	ISP_SATURATION_ATTR_S attr;
	memset(&attr, 0, sizeof(attr));

	if (CVI_ISP_GetSaturationAttr(PIPE, &attr) != 0) {
		printf("ERROR: GetSaturationAttr failed\n");
		return -1;
	}

	printf("Current: OpType=%d, Manual=%d\n", attr.enOpType, attr.stManual.Saturation);

	attr.enOpType = OP_TYPE_MANUAL;
	attr.stManual.Saturation = (CVI_U8)val;

	printf("Setting saturation to %d...\n", val);
	CVI_S32 ret = CVI_ISP_SetSaturationAttr(PIPE, &attr);
	if (ret != 0) {
		printf("ERROR: SetSaturationAttr failed, ret=%d\n", ret);
		return -1;
	}

	printf("Saturation set to %d OK\n", val);
	return 0;
}

static int cmd_wb(int rgain, int bgain)
{
	ISP_WB_ATTR_S attr;

	if (CVI_ISP_GetWBAttr(PIPE, &attr) != 0) {
		printf("ERROR: GetWBAttr failed\n");
		return -1;
	}

	attr.enOpType = OP_TYPE_MANUAL;
	attr.stManual.u16Rgain = (CVI_U16)rgain;
	attr.stManual.u16Grgain = 1024;
	attr.stManual.u16Gbgain = 1024;
	attr.stManual.u16Bgain = (CVI_U16)bgain;

	if (CVI_ISP_SetWBAttr(PIPE, &attr) != 0) {
		printf("ERROR: SetWBAttr failed\n");
		return -1;
	}

	printf("WB set: RGain=%d, BGain=%d\n", rgain, bgain);
	return 0;
}

static int cmd_exposure(int time_us, int again, int dgain)
{
	ISP_EXPOSURE_ATTR_S attr;

	if (CVI_ISP_GetExposureAttr(PIPE, &attr) != 0) {
		printf("ERROR: GetExposureAttr failed\n");
		return -1;
	}

	attr.enOpType = OP_TYPE_MANUAL;
	attr.stManual.enExpTimeOpType = OP_TYPE_MANUAL;
	attr.stManual.enAGainOpType = OP_TYPE_MANUAL;
	attr.stManual.enDGainOpType = OP_TYPE_MANUAL;
	attr.stManual.enISPDGainOpType = OP_TYPE_MANUAL;
	attr.stManual.u32ExpTime = (CVI_U32)time_us;
	attr.stManual.u32AGain = (CVI_U32)again;
	attr.stManual.u32DGain = (CVI_U32)dgain;
	attr.stManual.u32ISPDGain = 1024;

	if (CVI_ISP_SetExposureAttr(PIPE, &attr) != 0) {
		printf("ERROR: SetExposureAttr failed\n");
		return -1;
	}

	printf("Exposure: time=%dus, again=%d, dgain=%d\n", time_us, again, dgain);
	return 0;
}

static int cmd_ae_auto(void)
{
	ISP_EXPOSURE_ATTR_S attr;

	if (CVI_ISP_GetExposureAttr(PIPE, &attr) != 0)
		return -1;

	attr.enOpType = OP_TYPE_AUTO;

	if (CVI_ISP_SetExposureAttr(PIPE, &attr) != 0)
		return -1;

	printf("AE switched to AUTO\n");
	return 0;
}

static int cmd_wb_auto(void)
{
	ISP_WB_ATTR_S attr;

	if (CVI_ISP_GetWBAttr(PIPE, &attr) != 0)
		return -1;

	attr.enOpType = OP_TYPE_AUTO;

	if (CVI_ISP_SetWBAttr(PIPE, &attr) != 0)
		return -1;

	printf("AWB switched to AUTO\n");
	return 0;
}

int main(int argc, char *argv[])
{
	if (argc < 2) {
		usage();
		return 1;
	}

	/* Attach to existing ISP pipeline by opening the device */
	int fd = open("/dev/cvi-sys", 0);
	if (fd < 0) {
		printf("ERROR: Cannot open /dev/cvi-sys. Is the driver loaded?\n");
		return -1;
	}
	close(fd);

	/* Initialize system to map shared memory */
	CVI_SYS_Init();

	if (strcmp(argv[1], "info") == 0) {
		return cmd_info();
	} else if (strcmp(argv[1], "saturation") == 0 && argc >= 3) {
		return cmd_saturation(atoi(argv[2]));
	} else if (strcmp(argv[1], "wb") == 0 && argc >= 4) {
		return cmd_wb(atoi(argv[2]), atoi(argv[3]));
	} else if (strcmp(argv[1], "exposure") == 0 && argc >= 5) {
		return cmd_exposure(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
	} else if (strcmp(argv[1], "ae_auto") == 0) {
		return cmd_ae_auto();
	} else if (strcmp(argv[1], "wb_auto") == 0) {
		return cmd_wb_auto();
	} else {
		usage();
		return 1;
	}
}
