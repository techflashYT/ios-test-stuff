/*
 * IOS test stuff
 *
 * Copyright (C) 2025 Techflash
 */

#include <stdio.h>
#include <stdlib.h>
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <unistd.h>
#include "ios_hax.h"

static void *xfb = NULL;
static GXRModeObj *rmode = NULL;

// infloop: b [pc - 8]
static const u32 bombVal = 0xeafffffc;

int main(int argc, char **argv) {
	int fd;
	u32 srnprot;
	vu32 *sram;

	// all the normal libogc init crap
	VIDEO_Init();
	WPAD_Init();
	rmode = VIDEO_GetPreferredMode(NULL);
	xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
	console_init(xfb,20,20,rmode->fbWidth-20,rmode->xfbHeight-20,rmode->fbWidth*VI_DISPLAY_PIX_SZ);
	VIDEO_Configure(rmode);
	VIDEO_SetNextFramebuffer(xfb);
	VIDEO_ClearFrameBuffer(rmode, xfb, COLOR_BLACK);
	VIDEO_SetBlack(false);
	VIDEO_Flush();
	VIDEO_WaitVSync();
	if(rmode->viTVMode&VI_NON_INTERLACE) VIDEO_WaitVSync();

	puts("IOS test stuff, by Techflash");

	// sanity check that it's working at all
	puts("opening /dev/es (this should work)");
	fd = IOS_Open("/dev/es", 0);
	puts("done, closing");
	IOS_Close(fd);
	puts("done");

	if (!IOSHAX_ClaimPPCKERN()) {
		puts("exploit failed :(");
		return 1;
	}
	puts("got PPCKERN in AHBPROT");

	puts("carpet bombing SRAM in 1s");
	sleep(1);

	srnprot = *(vu32 *)0xcd800060;
	sram = (vu32 *)0xcd400000;
	printf("HW_SRNPROT: 0x%08x\n", srnprot);
	if (!(srnprot & 0x8)) {
		puts("no PPC SRAM access, enabling it");
		srnprot |= 0x8;
		*(vu32 *)0xcd800060 = srnprot;
	}

	if (srnprot & 0x20) {
		while (sram != (vu32 *)0xcd418000) {
			*sram = bombVal;
			sram++;
		}
	}
	else {
		while (sram != (vu32 *)0xcd408000) {
			*sram = bombVal;
			sram++;
		}
		sram = (vu32 *)0xcd410000;
		while (sram != (vu32 *)0xcd420000) {
			*sram = bombVal;
			sram++;
		}
	}

	puts("successfully nuked SRAM!");

	puts("trying to open /dev/es (this should hang)");
	fd = IOS_Open("/dev/es", 0);
	puts("done, closing");
	IOS_Close(fd);
	puts("done");

	while(1) {

		// Call WPAD_ScanPads each loop, this reads the latest controller states
		WPAD_ScanPads();

		// WPAD_ButtonsDown tells us which buttons were pressed in this loop
		// this is a "one shot" state which will not fire again until the button has been released
		u32 pressed = WPAD_ButtonsDown(0);

		// We return to the launcher application via exit
		if ( pressed & WPAD_BUTTON_HOME ) exit(0);

		// Wait for the next frame
		VIDEO_WaitVSync();
	}

	return 0;
}
