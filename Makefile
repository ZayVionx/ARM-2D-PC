.PHONY: help check build run clean rebuild sync example gui

SHELL 		 := cmd.exe
.SHELLFLAGS  := /d /c
PROJECT_GOAL := $(filter example gui,$(MAKECMDGOALS))
PROJECT 	 := $(if $(PROJECT_GOAL),$(PROJECT_GOAL),example)

help:
	@echo Available commands:
	@echo   make check    Check portable PC environment
	@echo   make build    Build ARM-2D PC example
	@echo   make run      Build and run ARM-2D PC example
	@echo   make clean    Remove build outputs
	@echo   make rebuild  Clean, then build

check:
	@pc-env\scripts\check.bat

build:
	@pc-env\scripts\build.bat $(PROJECT)

run:
	@pc-env\scripts\run.bat $(PROJECT)

clean:
	@pc-env\scripts\clean.bat

rebuild:
	@pc-env\scripts\clean.bat
	@pc-env\scripts\build.bat $(PROJECT)

sync:
	@pc-env\scripts\sync.bat

example gui:
	@rem project selector
	