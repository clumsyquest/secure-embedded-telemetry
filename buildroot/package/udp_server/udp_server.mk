UDP_SERVER_VERSION = $(TELEMETRY_VERSION)
UDP_SERVER_SITE = $(call github,clumsyquest,secure-embedded-telemetry,$(UDP_SERVER_VERSION))
UDP_SERVER_LICENSE = MIT
UDP_SERVER_LICENSE_FILES = LICENSE
UDP_SERVER_DEPENDENCIES = mbedtls

define UDP_SERVER_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -std=gnu17 -Wall -Wextra \
	-o $(@D)/udp_server $(@D)/rpi/udp_server.c $(@D)/rpi/rpi_encrypt.c \
	-lmbedcrypto $(TARGET_LDFLAGS)
endef

define UDP_SERVER_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 755 $(@D)/udp_server \
	$(TARGET_DIR)/usr/sbin/udp_server
endef

define UDP_SERVER_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 644 $(@D)/rpi/systemd/secure-telemetry-gw.service \
	$(TARGET_DIR)/usr/lib/systemd/system/secure-telemetry-gw.service
endef

$(eval $(generic-package))
