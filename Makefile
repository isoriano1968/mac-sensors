#
# This file and its contents are supplied under the terms of the
# Common Development and Distribution License ("CDDL"), version 1.0.
# You may only use this file in accordance with the terms of version
# 1.0 of the CDDL.
#
# A full copy of the text of the CDDL should have accompanied this
# source.  A copy of the CDDL is also available via the Internet at
# http://www.illumos.org/license/CDDL.
#

#
# Copyright 2026 Ignacio Soriano
#

# make [CC=gcc] [CFLAGS=...]
# make install [DESTDIR=...] [PREFIX=/usr] [PYTHON=/usr/bin/python3]

PREFIX ?=	/usr
PYTHON ?=	/usr/bin/python3
DESTDIR ?=
CC ?=		gcc
CFLAGS ?=	-O2 -Wall -Wextra
APP_ID =	org.openindiana.MacSensors

BINDIR =	$(DESTDIR)$(PREFIX)/bin
LIBDIR =	$(PREFIX)/lib
HELPERDIR =	$(DESTDIR)$(LIBDIR)/mac-sensors
APPDIR =	$(DESTDIR)$(PREFIX)/share/applications
ICONDIR =	$(DESTDIR)$(PREFIX)/share/icons/hicolor/scalable/apps
METADIR =	$(DESTDIR)$(PREFIX)/share/metainfo
SECDIR =	$(DESTDIR)/etc/security

all: ksensor-read

ksensor-read: ksensor-read.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ ksensor-read.c

# rm -f first: the installed files are read-only, so a second install
# into the same DESTDIR must not write over them
install: all
	mkdir -p $(BINDIR) $(HELPERDIR) $(APPDIR) $(ICONDIR) $(METADIR) \
	    $(SECDIR)/exec_attr.d $(SECDIR)/prof_attr.d
	rm -f $(BINDIR)/mac-sensors $(HELPERDIR)/ksensor-read \
	    $(SECDIR)/exec_attr.d/mac-sensors $(SECDIR)/prof_attr.d/mac-sensors
	sed -e '1s|^#!.*|#!$(PYTHON)|' -e 's|@LIBDIR@|$(LIBDIR)|' \
	    mac-sensors > $(BINDIR)/mac-sensors
	chmod 555 $(BINDIR)/mac-sensors
	cp ksensor-read $(HELPERDIR)/ksensor-read
	chmod 555 $(HELPERDIR)/ksensor-read
	sed -e 's|@LIBDIR@|$(LIBDIR)|' data/mac-sensors.exec_attr \
	    > $(SECDIR)/exec_attr.d/mac-sensors
	cp data/mac-sensors.prof_attr $(SECDIR)/prof_attr.d/mac-sensors
	chmod 444 $(SECDIR)/exec_attr.d/mac-sensors \
	    $(SECDIR)/prof_attr.d/mac-sensors
	cp -f data/$(APP_ID).desktop $(APPDIR)/
	cp -f data/$(APP_ID).svg $(ICONDIR)/
	cp -f data/$(APP_ID).metainfo.xml $(METADIR)/

check: all
	$(PYTHON) -m py_compile mac-sensors
	rm -rf __pycache__

clean:
	rm -f ksensor-read

.PHONY: all install check clean
