FLASK_PROJECT_VERSION = $(TELEMETRY_VERSION)
FLASK_PROJECT_SITE = $(call github,clumsyquest,secure-embedded-telemetry,$(FLASK_PROJECT_VERSION))
FLASK_PROJECT_LICENSE = MIT
FLASK_PROJECT_LICENSE_FILES = LICENSE
FLASK_PROJECT_DEPENDENCIES = python3 python-flask


define FLASK_PROJECT_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 644 $(@D)/rpi/dashboard/app.py \
	$(TARGET_DIR)/usr\/lib/secure-telemetry-dashboard/app.py
endef

define FLASK_PROJECT_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 644 $(@D)/rpi/systemd/flask_app.service \
		    $(TARGET_DIR)/usr/lib/systemd/system/flask_app.service
endef

$(eval $(generic-package))
