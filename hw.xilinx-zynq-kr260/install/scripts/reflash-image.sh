#!/bin/sh
#
# A script for flashing an IFS or Boot Image to QSPI flash on Xilinx Ultrascale.
#

DRIVER_ARGS="-s verbose=2,numcs=1,soc=input_clk=80000000:bus_speed=40000000:irq=47:base_addr=0xFF0F0100:delay_addr=0xFF180390:rst_addr=0xFF5E0238:clk_id=21"

# Write to the offset provided in https://xilinx-wiki.atlassian.net/wiki/spaces/A/pages/1641152513/Kria+SOMs+Starter+Kits#K26-Memory-Devices
# of QSPI flash.
let BOOTA_IMAGE_OFFSET=0x200000
let BOOTB_IMAGE_OFFSET=0xF80000
# If you need to change the max size, make sure to adjust the IFS_OFFSET
# accordingly.
let BOOT_IMAGE_MAX_SIZE_MB=12

#This below IFS address is referred from the above xilinx URL.
let IFS_OFFSET=0x2280000
# Limited to 28M since the kr260 boards only have 64MiB QSPI Flash.
# We'll allocate 12M for Boot Image and 28M for IFS.
let IFS_MAX_SIZE_MB=28

fini()
{
	rm -f $IMAGE_ORIG $IMAGE_TMP $IMAGE_ORIG_CKSUM $IMAGE_TMP_CKSUM > /dev/null

	echo -n "\nScript exiting. Restarting flash driver..."
	slay -f devf-xzynq-qspi

	# Wait for the driver to terminate properly.
	while [ $? -ne 0 ]
	do
		echo -n .
		sleep 1
		slay -f devf-xzynq-qspi
	done

	devf-xzynq-qspi -r -v $DRIVER_ARGS

	DEVF_DEVICE=/dev/fs0
	echo "\nWaiting for flash device" $DEVF_DEVICE "..."
	waitfor $DEVF_DEVICE
	if test $? -ne 0; then
		echo "ERROR!!!\nCan't find flash device" $DEVF_DEVICE
		echo "\nFlash driver wasn't started successfully."
		exit 1
	fi

	echo "\nFlash driver was restarted successfully."
	exit $1
}

print_usage()
{
	SCRIPT_NAME="${0##*/}"

	echo "$SCRIPT_NAME - A script for flashing an IFS or Boot Image to QSPI flash on Xilinx Ultrascale\n"

	echo "Usage: $SCRIPT_NAME IMAGE_TYPE IMAGE_FILE"
	echo "  IMAGE_TYPE must be 'IFS' or 'BOOTA' or 'BOOTB'"
	echo "  IMAGE_FILE must be the path of the image file you would like to flash\n"

	echo "If flashing an 'IFS' image, it will be flashed to QSPI flash offset"\
		""$IFS_OFFSET" and must have a maximum size of "$IFS_MAX_SIZE_MB" MiB."
	echo "If flashing a 'BOOTA' image, it will be flashed to QSPI flash offset"\
		""$BOOTA_IMAGE_OFFSET" and must have a maximum size of"\
		""$BOOT_IMAGE_MAX_SIZE_MB" MiB."
	echo "If flashing a 'BOOTB' image, it will be flashed to QSPI flash offset"\
		""$BOOTB_IMAGE_OFFSET" and must have a maximum size of"\
		""$BOOT_IMAGE_MAX_SIZE_MB" MiB."
}

# Check image type
IMAGE_TYPE=$1
if [ "$IMAGE_TYPE" == "ifs" ] || [ "$IMAGE_TYPE" == "IFS" ]; then
	# Change IMAGE_TYPE to more readable/printable string.
	IMAGE_TYPE="IFS"
	OFFSET=$IFS_OFFSET
	MAX_FILE_SIZE_MB=$IFS_MAX_SIZE_MB
elif [ "$IMAGE_TYPE" == "boota" ] || [ "$IMAGE_TYPE" == "BOOTA" ]; then
	# Change IMAGE_TYPE to more readable/printable string.
	IMAGE_TYPE="Boot Image"
	OFFSET=$BOOTA_IMAGE_OFFSET
	MAX_FILE_SIZE_MB=$BOOT_IMAGE_MAX_SIZE_MB
elif [ "$IMAGE_TYPE" == "bootb" ] || [ "$IMAGE_TYPE" == "BOOTB" ]; then
	# Change IMAGE_TYPE to more readable/printable string.
	IMAGE_TYPE="Boot Image"
	OFFSET=$BOOTB_IMAGE_OFFSET
	MAX_FILE_SIZE_MB=$BOOT_IMAGE_MAX_SIZE_MB
else
	print_usage;
	exit 1;
fi

# Check image file
IMAGE_FILENAME=$2
if [ "$IMAGE_FILENAME" == "" ]; then
	print_usage;
	exit 1;
fi

if ! test -f $IMAGE_FILENAME; then
	echo "No such file <"$IMAGE_FILENAME">!"
	echo "ERROR!!!\nPlease provide a valid path to the $IMAGE_TYPE binary file."
	exit 1;
fi

# Check utilities required for this script to work correctly
set -A REQUIRED_BINARIES "awk" "cp" "cksum" "dd" "devf-xzynq-qspi"\
	"diff" "flashctl" "printf" "slay" "sleep" "wc"

for i in ${REQUIRED_BINARIES[@]}; do
	if ! which $i > /dev/null; then
		echo "Can't find $i! $i is required for this script to work!"
		exit 1;
	fi
done

IMAGE_ORIG="/dev/shmem/image.orig"

echo ""
echo "Starting $IMAGE_TYPE reflash process."
echo "Takes up to 5 minutes.\n"

# Copy image to RAM
echo "Copying $IMAGE_TYPE file..."
cp -v $IMAGE_FILENAME $IMAGE_ORIG
if test $? -ne 0; then
	echo "ERROR!!!\nCopying failed.\n"
	fini 1
fi

# Check file size to avoid overwriting other parts of flash
let MAX_FILE_SIZE_BYTES=$MAX_FILE_SIZE_MB*0x100000
# File size in bytes
FILE_SIZE=`wc -c $IMAGE_ORIG | awk '{ print $1 }'`

if [[ $FILE_SIZE -gt $MAX_FILE_SIZE_BYTES ]];then
	echo "File is too large (max $MAX_FILE_SIZE_MB MB)"
	fini 1
fi

BLOCK_SIZE=4096
let "block_count=($FILE_SIZE+$BLOCK_SIZE-1)/$BLOCK_SIZE"
let "bytes_to_align=($block_count * $BLOCK_SIZE) - $FILE_SIZE"
let SKIP_SIZE=$OFFSET/$BLOCK_SIZE

echo "Aligning $IMAGE_TYPE..."
dd if=/dev/zero bs=1 count=$bytes_to_align >> $IMAGE_ORIG 2>/dev/null
if test $? -ne 0; then
	echo "ERROR!!!\nImage alignment failed.\n"
	fini 1
fi
echo "$IMAGE_TYPE alignment finished."

echo -n "\nSlaying flash driver..."
slay -f devf-xzynq-qspi

while [ $? -ne 0 ]
do
	echo -n .
	sleep 1
	slay -f devf-xzynq-qspi
done

echo "\nStarting flash driver..."
devf-xzynq-qspi -v -f3 -r $DRIVER_ARGS

DEVF_DEVICE=/dev/fs0
echo "Waiting for flash device" $DEVF_DEVICE
waitfor $DEVF_DEVICE
if test $? -ne 0; then
	echo "ERROR!!!\nCan't find flash device" $DEVF_DEVICE
	echo "$IMAGE_TYPE programming failed!\n"
	fini 1
fi

echo "\nErasing old $IMAGE_TYPE..."
echo "flashctl -vvv -p $DEVF_DEVICE -e -o $OFFSET -l ${MAX_FILE_SIZE_MB}M"
flashctl -vvv -p $DEVF_DEVICE -e -o $OFFSET -l ${MAX_FILE_SIZE_MB}M
if test $? -ne 0; then
	echo "ERROR!!!\nflashctl failed, flash erase not completed.\n"
	fini 1
fi

# Write image to offset OFFSET
echo "Writing new $IMAGE_TYPE to flash..."
echo "dd if=$IMAGE_ORIG of=$DEVF_DEVICE bs=$BLOCK_SIZE seek=$SKIP_SIZE 2> /dev/null"
dd if=$IMAGE_ORIG of=$DEVF_DEVICE bs=$BLOCK_SIZE seek=$SKIP_SIZE 2> /dev/null
if test $? -ne 0; then
	echo "ERROR!!!\nWriting $IMAGE_TYPE failed.\n"
	fini 1
fi
echo "Done.\n"

# Read image from flash
IMAGE_TMP="/dev/shmem/image.tmp"
echo "Reading $IMAGE_TYPE from flash..."
echo "dd if=$DEVF_DEVICE of=$IMAGE_TMP bs=$BLOCK_SIZE skip=$SKIP_SIZE count=$block_count 2> /dev/null"
dd if=$DEVF_DEVICE of=$IMAGE_TMP bs=$BLOCK_SIZE skip=$SKIP_SIZE count=$block_count 2> /dev/null
if test $? -ne 0; then
	echo "ERROR!!!\nReading $IMAGE_TYPE failed.\n"
	fini 1
fi
echo "Done.\n"

echo "Calculating cksums..."
# Original image checksum
# Use exit_status to check the return code of cksum, not awk
IMAGE_ORIG_CKSUM="$IMAGE_ORIG.cksum"
exit_status=`{ { cksum $IMAGE_ORIG ; printf $? 1>&3; } | awk '{print $1, $2}' > $IMAGE_ORIG_CKSUM; } 3>&1`
if test $exit_status -ne 0; then
	echo "ERROR!!!\ncksum of original $IMAGE_TYPE failed.\n"
	fini 1
fi

# File from flash
# Use exit_status to check the return code of cksum, not awk
IMAGE_TMP_CKSUM="$IMAGE_TMP.cksum"
exit_status=`{ { cksum $IMAGE_TMP ; printf $? 1>&3; } | awk '{print $1, $2}' > $IMAGE_TMP_CKSUM; } 3>&1`
if test $exit_status -ne 0; then
	echo "ERROR!!!\ncksum of $IMAGE_TYPE in flash failed.\n"
	fini 1
fi

echo "Comparing cksums...\n"
diff $IMAGE_ORIG_CKSUM $IMAGE_TMP_CKSUM

if test $? -ne 0; then
	echo "ERROR!!!\n$IMAGE_TYPE file cksum differs from flash version!!!"
	echo "$IMAGE_TYPE programming failed!"
	echo "Check if NOR flash is write protected!"
	echo "Please try again!"
	fini 2
else
	echo "$IMAGE_TYPE successfully programmed to flash."
	echo "Done."
fi

fini 0
