BUILD_DIR ?= build
OBJ_DIR   ?= obj

CC_SRC  := $(wildcard ../../../pc-env/arm2d_host/*.c)
CC_SRC  += $(wildcard ../../../gui/gui_app/*.c)
CC_SRC  += $(wildcard ../../../gui/gui_task/*.c)
CC_SRC  += $(wildcard ../../../gui/gui_resource/*.c)
CC_SRC  += $(wildcard platform/*.c)
CC_SRC  += $(wildcard platform/math/*.c)
CC_SRC  += $(wildcard ../../Library/Source/*.c)
CC_SRC  += $(wildcard ../../Helper/Source/*.c)

CC_INC  := ../../../pc-env/arm2d_host/platform
CC_INC  += ../../../pc-env/arm2d_host
CC_INC  += ../../../gui/gui_app
CC_INC  += ../../../gui/gui_task
CC_INC  += ../../../gui/gui_resource
CC_INC  += platform
CC_INC  += platform/math
CC_INC  += platform/math/dsp
CC_INC  += ../../Library/Include
CC_INC  += ../../Helper/Include
CC_INC  += ../../Helper/built_in


CC_DEF  := ARM_SECTION\(x\)=
CC_DEF  += _RTE_
CC_DEF  += VT_SCALING_RATIO=1

ifeq ($(OS),Windows_NT)
	CROSS   := i686-w64-mingw32-
	CC      := $(CROSS)gcc
	OUT     := $(BUILD_DIR)/arm_2d.exe
	RM      := cmd /c rd /s /q
	LD_INC  := sdl2/32/lib/x86
	LD_LIB  := SDL2main SDL2
	CC_INC  += sdl2/32/include
	CCFLAG  += -w
	LDFLAG  += -Wl,--warn-common
	LDFLAG  += -Wl,--gc-sections
app: $(BUILD_DIR)/SDL2.dll $(OUT)
else
	CC      := clang
	OUT     := $(BUILD_DIR)/arm_2d
	RM      := rm -rf
	LD_LIB  := SDL2
	CCFLAG  += -w
	LDFLAG  += -Wl,--warn-common
	LDFLAG  += -Wl,--gc-sections
app: $(OUT)
endif

CCFLAG  += -std=gnu11 -MMD -g
CCFLAG  += -ffunction-sections -fdata-sections
CCFLAG  += -fno-ms-extensions
CCFLAG  += -Wno-macro-redefined
CCFLAG  += -Ofast
CCFLAG  += -flto

LDFLAG  += -flto
LDFLAG  += -lpthread

.DEFAULT_GOAL = all

ifeq (${wildcard $(OBJ_DIR)},)
$(shell mkdir $(OBJ_DIR))
endif

ifeq (${wildcard $(BUILD_DIR)},)
$(shell mkdir $(BUILD_DIR))
endif

CC_OBJ := $(addprefix $(OBJ_DIR)/,$(addsuffix .o,$(notdir $(CC_SRC))))

$(foreach src,$(CC_SRC),$(eval $(OBJ_DIR)/$(notdir $(src)).o : $(src)))

-include $(CC_OBJ:%.o=%.d)

CCSuffix := $(CCFLAG) $(addprefix -I,$(CC_INC)) $(addprefix -D,$(CC_DEF))
LDSuffix := $(LDFLAG) $(addprefix -L,$(LD_INC))
LDLibs   := $(addprefix -l,$(LD_LIB))

.PHONY: all
all: app
	@echo Build Completed.

$(BUILD_DIR)/SDL2.dll:
	@echo Copy SDL2.dll
	@-cmd /c copy /Y sdl2\32\bin\SDL2.dll "$(subst /,\,$(BUILD_DIR))\SDL2.dll"

$(OUT): $(CC_OBJ)
	@echo Linking $(OUT) ...
	@$(CC) $(CC_OBJ) $(LDSuffix) $(LDLibs) -o $(OUT)

$(OBJ_DIR)/%.c.o:
	@echo Compile $(@F:.o=) ...
	@$(CC) -c $< -o $@ $(CCSuffix)

.PHONY: clean
clean:
	@-$(RM) $(BUILD_DIR)
	@-$(RM) $(OBJ_DIR)
	@echo Clean Completed.