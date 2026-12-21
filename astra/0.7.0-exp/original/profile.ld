ENTRY(profile)
getenv = 0x13bf360;
__android_log_print = 0x13bf3c0;
__system_property_get = 0x13bf3e0;
SECTIONS {
 . = 0x13c0020;
 .code : { *(.text.profile) *(.text*) *(.rodata*) }
 /DISCARD/ : { *(.comment) *(.eh_frame*) }
}
