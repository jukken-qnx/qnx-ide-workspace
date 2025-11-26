@lib/__LIBSSL__=usr/lib/__LIBSSL__
@lib/__LIBCURL__=usr/lib/__LIBCURL__
@lib/__LIBCARES__=usr/lib/__LIBCARES__
@/bin/setkey=sbin/setkey
@lib/__LIBLZMA__=usr/lib/__LIBLZMA__
@[perms=555] bin/cleanup_tmp=__TOOL_DIR__/inputs/cleanup_tmp
#if defined(__WIFIDEVICE__)
@bin/wpa_supplicant-2.11=usr/sbin/wpa_supplicant-2.11
#endif
@# local/snippets/system_files.custom
@# Placeholder for local list of files to add to system partition
@bin/secpol=bin/secpol
@bin/io-usb-otg=sbin/io-usb-otg
@lib/dll/devu-hcd-xhci.so=lib/dll/devu-hcd-xhci.so
@lib/dll/devu-hcd-ehci.so=lib/dll/devu-hcd-ehci.so
@lib/dll/devu-hcd-uhci.so=lib/dll/devu-hcd-uhci.so
@lib/__LIBUSBDI__=lib/__LIBUSBDI__
@lib/dll/fs-dos.so=lib/dll/fs-dos.so
@[perms=555] etc/startup/pinger.sh={
@#!/bin/sh
@# Script to ping all interfaces of our host as a means of getting our own address into the arp cache
@if ! ifconfig | grep 'inet .\*broadcast' | grep -v 0.0.0.0 >/dev/null; then
@	exit
@fi
@if [ "$1" = delay ]; then
@	# It can take several seconds after start-up before io-sock is capable of pinging.
@	sleep 6
@fi
@# Also use an address by replacing the last octet of our address with 1.
@guessed_addr=`ifconfig | grep broad | sed -r 's/.\*broadcast ([0-9]+\\\\.[0-9]+\\\\.[0-9]+)\\\\..\*/\\\\1.1/'`
@addr_list=10.162.104.196:192.168.110.1:192.168.46.1:$guessed_addr
@IFS=:
@for ip in $addr_list; do
@	ping -c 1 -t 1 $ip >/dev/null 2>&1 &
@done
@}
#if defined(OPT_IO_SOCK_DIAG_yes)
@lib/dll/devs-vmx-diag.so=lib/dll/devs-vmx-diag.so
#else
@lib/dll/devs-vmx.so=lib/dll/devs-vmx.so
#endif
