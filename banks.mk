# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := track field flow view scene
SP_BANK_track := 16
SP_BANK_field := 18
SP_BANK_flow := 19
SP_BANK_view := 17
SP_BANK_scene := 13
SP_PAGE_NAMES := boot disk
SP_PAGE_boot := 40
SP_PAGE_disk := 41

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_track := 
SP_ASSETS_field := 
SP_ASSETS_flow := 
SP_ASSETS_view := 
SP_ASSETS_scene := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank track: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_track)),$(TMP_DIR)/bank_track.o)
$(TMP_DIR)/bank_track.o: $(call sp_lst_files,src/track/track.lst) $(SP_ASSETS_track) $(DEPS) | dirs
	$(SAY) "  CC    bank track (src/track/track.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_track) -o$@

# Bank field: 16K bank 18, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_field)),$(TMP_DIR)/bank_field.o)
$(TMP_DIR)/bank_field.o: $(call sp_lst_files,src/field/field.lst) $(SP_ASSETS_field) $(DEPS) | dirs
	$(SAY) "  CC    bank field (src/field/field.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18 --constsegBANK_18 \
		--datasegBANK_18 --bsssegBANK_18 \
		$(SP_SRCS_field) -o$@

# Bank flow: 16K bank 19, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_flow)),$(TMP_DIR)/bank_flow.o)
$(TMP_DIR)/bank_flow.o: $(call sp_lst_files,src/flow/flow.lst) $(SP_ASSETS_flow) $(DEPS) | dirs
	$(SAY) "  CC    bank flow (src/flow/flow.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_19 --constsegBANK_19 \
		--datasegBANK_19 --bsssegBANK_19 \
		$(SP_SRCS_flow) -o$@

# Bank view: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_view) -o$@

# Bank scene: 16K bank 13, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_scene)),$(TMP_DIR)/bank_scene.o)
$(TMP_DIR)/bank_scene.o: $(call sp_lst_files,src/scene/scene.lst) $(SP_ASSETS_scene) $(DEPS) | dirs
	$(SAY) "  CC    bank scene (src/scene/scene.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_13 --constsegBANK_13 \
		--datasegBANK_13 --bsssegBANK_13 \
		$(SP_SRCS_scene) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@
