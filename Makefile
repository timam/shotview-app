.PHONY: build run dev test clean

export PHOTO ?= prototype/photos/IMG_2846.jpg

build:
	cmake --preset release -DBUILD_TESTING=ON
	cmake --build --preset release

run: preset = release
dev: preset = debug
run dev:
	cmake --preset $(preset)
	cmake --build --preset $(preset) --target VShot
ifeq ($(OS),Windows_NT)
	build/$(preset)/VShot.exe "$(PHOTO)"
else
	@case "$$PHOTO" in /*) photo="$$PHOTO" ;; *) photo="$$PWD/$$PHOTO" ;; esac; \
	open -n build/$(preset)/VShot.app --args "$$photo"
endif

test: build
	ctest --preset release --no-tests=error

clean:
ifneq ($(wildcard build/debug/build.ninja),)
	cmake --build --preset debug --target clean
endif
ifneq ($(wildcard build/release/build.ninja),)
	cmake --build --preset release --target clean
endif
