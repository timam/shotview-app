.PHONY: build run dev test qa clean

export PHOTO ?= prototype/photos/IMG_2846.jpg

build:
	cmake --preset release -DBUILD_TESTING=ON
	cmake --build --preset release

ifneq ($(OS),Windows_NT)
.PHONY: install pkg
install:
	@test "$$(uname -s)" = Darwin || { echo "This installer requires macOS."; exit 1; }
	cmake --preset release
	cmake --build --preset release --target VShot
	sh src/platform/macos/install.sh

pkg:
	@test "$$(uname -s)" = Darwin || { echo "This installer requires macOS."; exit 1; }
	cmake --preset release
	cmake --build --preset release --target VShot
	@stage=$$(mktemp -d); trap 'rm -rf "$$stage"' EXIT; \
		APPLICATIONS_DIR="$$stage" sh src/platform/macos/install.sh && \
		sh src/platform/macos/installer/package-pkg.sh "$$stage/VShot.app" build/VShot.pkg
endif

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

qa: test
	cmake --build --preset release --target VShot_qmllint
	build/release/tst_platform
	build/release/tst_viewer navigation
	cmake -E env VSHOT_TEST_TRASH=1 build/release/tst_e2e

clean:
ifneq ($(wildcard build/debug/build.ninja),)
	cmake --build --preset debug --target clean
endif
ifneq ($(wildcard build/release/build.ninja),)
	cmake --build --preset release --target clean
endif
