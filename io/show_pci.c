/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

#include <stdlib.h>
#include <stdio.h>
#include <pci/pci.h>
#include <pci/pci_ccode.h>
#include <pci/pci_id.h>
#include <errno.h>
#include <string.h>
#include <sys/neutrino.h>

void display_info( pci_bdf_t bdf )
{
	int i;
	pci_vid_t vid;
	pci_did_t did;
	pci_devhdl_t hdl;
	pci_err_t ret;

	ret = pci_device_read_did(bdf, &did);
	if (ret != PCI_ERR_OK)
	{
		fprintf(stderr, "pci_device_read error: %s\n", pci_strerror(ret));
		return;
	}

	ret = pci_device_read_vid( bdf, &vid);
	if (ret != PCI_ERR_OK)
	{
		fprintf(stderr, "pci_device_read_vid error: %s\n", pci_strerror(ret));
		return;
	}

	printf ("Found a card with vendor id %#x, device id: %#x\n", vid, did );

	hdl = pci_device_attach(bdf, pci_attachFlags_DEFAULT, &ret);
	if (hdl != NULL)
	{
		pci_ba_t ba[7];    // the maximum number of entries that can be returned
		int_t nba = NELEMENTS(ba);
		pci_irq_t irq[10];    // the maximum number of expected entries based on capabilities
		int_t nirq = NELEMENTS(irq);

		ret = pci_device_read_irq(hdl, &nirq, irq);
		if ((ret == PCI_ERR_OK) && (nirq > 0))
		{
			for (i=0; i<nirq; i++)
			{
				printf("It has interrupt %#x (%d)\n", irq[i], irq[i]);
			}
		}
		ret = pci_device_read_ba(hdl, &nba, ba, pci_reqType_e_UNSPECIFIED);
		if ((ret == PCI_ERR_OK) && (nba > 0))
		{
			for (i=0; i<nba; i++)
			{
				if( ba[i].type == pci_asType_e_IO )
				{
					printf("IO space at %#lx for %#lx bytes\n",ba[i].addr, ba[i].size);
				}
				if ( ba[i].type == pci_asType_e_MEM )
				{
					printf("Memory space at %#lx for %#lx bytes\n", ba[i].addr, ba[i].size);
				}
			}
		}
		if ( (ret = pci_device_detach(hdl)) != PCI_ERR_OK )
		{
			fprintf(stderr, "pci_device_detach error: %s\n", pci_strerror(ret));
			return;
		}
	}
	else
	{
		// If another service has exclusive ownership, we won't be able to attach (likely ethernet and audio)
		printf("Couldn't attach to device B%u:D%u:F%u, error: %s\n", PCI_BUS(bdf), PCI_DEV(bdf), PCI_FUNC(bdf), pci_strerror(ret));
	}
	return;
}

int main(int argc, char *argv[]) {
	pci_bdf_t bdf =  PCI_BDF_NONE;
	uint_t idx = 0;
	int ret;

	// If ThreadCtl is not done, pci-server will hang
	ret = ThreadCtl(_NTO_TCTL_IO, NULL);
	if (ret != EOK)
	{
		printf("\nUnable to obtain I/O privilege %s\n", strerror(ret));
		if (ret == EPERM) printf("You need to be root\n\n");
		else printf("\n");
		exit(ret);
	}

	printf("\n ethernet drivers... \n");
	bdf = pci_device_find(idx, PCI_VID_ANY, PCI_DID_ANY, PCI_CCODE_NET_ETHERNET );
	if ( bdf != PCI_BDF_NONE) {
		display_info(bdf);
	}

	printf("\n vga display device... \n");
	bdf = pci_device_find(idx, PCI_VID_ANY, PCI_DID_ANY, PCI_CCODE_DISPLAY_VGA_COMPAT );
	if (bdf != PCI_BDF_NONE) {
		display_info(bdf);
	}

	printf("\n Audio device... \n");
	bdf = pci_device_find(idx, PCI_VID_ANY, PCI_DID_ANY, PCI_CCODE_MMEDIA_AUDIO );
	if (bdf != PCI_BDF_NONE) {
		display_info(bdf);
	}
	return EXIT_SUCCESS;
}
