AEOLUS_PI_VERSION = 1.0
AEOLUS_PI_SITE = $(BR2_EXTERNAL_AEOLUS_PATH)/..
AEOLUS_PI_SITE_METHOD = local
AEOLUS_PI_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = \
	--exclude=/buildroot --exclude=/buildroot-ext --exclude=/build \
	--exclude='/cmake-build-*' --exclude=/archive --exclude=/tools \
	--exclude=/Model --exclude=.DS_Store
AEOLUS_PI_LICENSE = GPL-3.0+
AEOLUS_PI_LICENSE_FILES = LICENSE.txt
AEOLUS_PI_DEPENDENCIES = adamstark-audiofile alsa-lib cpp-httplib json-for-modern-cpp
AEOLUS_PI_SUPPORTS_IN_SOURCE_BUILD = NO
AEOLUS_PI_CMAKE_BACKEND = ninja

$(eval $(cmake-package))
