.PHONY: help check build run clean rebuild sync

SHELL := cmd.exe
.SHELLFLAGS := /d /c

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
	@pc-env\scripts\build.bat

run:
	@pc-env\scripts\run.bat

clean:
	@pc-env\scripts\clean.bat

rebuild:
	@pc-env\scripts\clean.bat
	@pc-env\scripts\build.bat

sync:
	@pc-env\scripts\sync.bat
