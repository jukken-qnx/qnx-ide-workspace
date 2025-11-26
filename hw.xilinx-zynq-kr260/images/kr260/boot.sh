## RAM variables
## NOTE: This value must match the '[image=<start_addr>]' value in the build file.
setenv qnx_ifs_addr_ram 0x100000

## MMC variables
setenv qnx_ifs_file "QNX-IFS"
## MMC cmds
setenv qnx_load_ifs_mmc "fatload ${devtype} ${devnum} ${qnx_ifs_addr_ram} ${qnx_ifs_file}"
setenv qnx_mmc_boot "run qnx_load_ifs_mmc && run qnx_bootm"

## QSPI variables
setenv qspi_bus 0
setenv qspi_cs 0
#In u-boot arguments will specify the location to read system.dtb and IFS from QSPI flash.
setenv qnx_ifs_addr_qspi       0x2280000
setenv qnx_ifs_max_size_qspi   0x1C00000

## QSPI cmds
setenv qspi_probe "sf probe ${qspi_bus}:${qspi_cs} 0 0"
setenv qnx_load_ifs_qspi "sf  read  ${qnx_ifs_addr_ram} ${qnx_ifs_addr_qspi} ${qnx_ifs_max_size_qspi}"
setenv qnx_qspi_boot "run qspi_probe && run qnx_load_ifs_qspi && run qnx_bootm"
## QNX boot
setenv qnx_bootm "bootm ${qnx_ifs_addr_ram} - ${fdtcontroladdr}"
## Uncomment for MMC boot.
setenv bootcmd "run qnx_mmc_boot"
## Uncomment for QSPI boot.
# setenv bootcmd "run qnx_qspi_boot"
boot
