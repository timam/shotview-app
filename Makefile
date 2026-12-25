.PHONY: build run dev test qa clean

export PHOTO ?= prototype/photos/IMG_2846.jpg

build:
	cmake --preset release -DBUILD_TESTING=ON
	cmake --build --preset release

ifneq ($(OS),Windows_NT)
.PHONY: install pkg dmg appstore
install:
	@test "$$(uname -s)" = Darwin || { echo "This installer requires macOS."; exit 1; }
	@! pgrep -qf '/ShotView.app/Contents/MacOS/ShotVie[w]' || { echo "Quit ShotView first."; exit 1; }
	@{ cmake --preset release && cmake --build --preset release --target ShotView && \
		SANDBOX=1 sh src/platform/macos/install.sh; } || \
		{ echo "FAILED: ShotView was not installed. See the error above."; exit 1; }
	@sh src/platform/macos/reset.sh || \
		{ echo "FAILED: ShotView was installed, but its old data was not cleared."; exit 1; }
	@echo "SUCCESS: ShotView is installed in $${APPLICATIONS_DIR:-/Applications}."

pkg:
	@test "$$(uname -s)" = Darwin || { echo "This installer requires macOS."; exit 1; }
	cmake --preset release
	cmake --build --preset release --target ShotView
	@stage=$$(mktemp -d); trap 'rm -rf "$$stage"' EXIT; \
		APPLICATIONS_DIR="$$stage" sh src/platform/macos/install.sh && \
		sh src/platform/macos/installer/package-pkg.sh "$$stage/ShotView.app" build/ShotView.pkg

dmg: installer = src/platform/macos/installer
dmg:
	@test "$$(uname -s)" = Darwin || { echo "This installer requires macOS."; exit 1; }
	cmake --preset release
	cmake --build --preset release --target ShotView
	@test -x build/dmg-tools/bin/dmgbuild || { python3 -m venv build/dmg-tools && \
		build/dmg-tools/bin/pip install --quiet dmgbuild==1.6.7; }
	@stage=$$(mktemp -d); trap 'rm -rf "$$stage"' EXIT; \
		APPLICATIONS_DIR="$$stage" sh src/platform/macos/install.sh && \
		build/dmg-tools/bin/dmgbuild -s $(installer)/dmg.py -D app="$$stage/ShotView.app" \
			-D installer=$(installer) ShotView "$$stage/ShotView.dmg" && \
		mv -f "$$stage/ShotView.dmg" build/ShotView.dmg

appstore:
	@test "$$(uname -s)" = Darwin || { echo "This installer requires macOS."; exit 1; }
	sh src/platform/macos/appstore/libraries.sh build/appstore-sdk 14.4
	cmake --preset macos-appstore
	cmake --build --preset macos-appstore --target ShotView
	rm -rf build/appstore/ShotView.app
	mkdir -p build/appstore
	BUILD_DIR=build/macos-appstore APPLICATIONS_DIR="$$PWD/build/appstore" sh src/platform/macos/install.sh
	sh src/platform/macos/appstore/package.sh build/appstore/ShotView.app build/ShotView-AppStore.pkg
endif

run: preset = release
dev: preset = debug
run dev:
	cmake --preset $(preset)
	cmake --build --preset $(preset) --target ShotView
ifeq ($(OS),Windows_NT)
	build/$(preset)/ShotView.exe "$(PHOTO)"
else
	@case "$$PHOTO" in /*) photo="$$PHOTO" ;; *) photo="$$PWD/$$PHOTO" ;; esac; \
	open -n build/$(preset)/ShotView.app --args "$$photo"
endif

test: build
	ctest --preset release --no-tests=error

qa: test
	cmake --build --preset release --target ShotView_qmllint
	build/release/tst_platform
	build/release/tst_viewer navigation
	cmake -E env SHOTVIEW_TEST_TRASH=1 build/release/tst_e2e

clean:
ifneq ($(wildcard build/debug/build.ninja),)
	cmake --build --preset debug --target clean
endif
ifneq ($(wildcard build/release/build.ninja),)
	cmake --build --preset release --target clean
endif
