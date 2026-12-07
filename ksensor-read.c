/*
 * This file and its contents are supplied under the terms of the
 * Common Development and Distribution License ("CDDL"), version 1.0.
 * You may only use this file in accordance with the terms of version
 * 1.0 of the CDDL.
 *
 * A full copy of the text of the CDDL should have accompanied this
 * source.  A copy of the CDDL is also available via the Internet at
 * http://www.illumos.org/license/CDDL.
 */

/*
 * Copyright 2026 Ignacio Soriano
 */

/*
 * ksensor-read: print the temperature sensors of the illumos kernel sensor
 * framework (/dev/sensors/temperature/<class>/<name>), one per line:
 *
 *	<class>/<name> <unit> <granularity> <value>
 *
 * The nodes are root 0600 and ksensor_open() also requires drv_priv(), so
 * a normal user needs file_dac_read and sys_devices to open them. Mac
 * Sensors runs this helper with pfexec(1) through the "Mac Sensors" rights
 * profile (exec_attr.d/mac-sensors), which grants exactly those two, so the
 * GTK application itself never runs with privileges.
 *
 * The helper takes no arguments and reads nothing but the nodes under
 * SENSOR_DIR. Before it opens any of them it drops every privilege but
 * file_read and the two above, and empties its inheritable and limit
 * sets; after the nodes are read it drops the two.
 */

#include <sys/types.h>
#include <sys/ioccom.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <priv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define	SENSOR_DIR	"/dev/sensors/temperature"

/*
 * From <sys/sensors.h>, which OpenIndiana does not deliver: the scalar
 * ioctl and its structure (a stable interface of ksensor(9E)).
 */
#define	SENSOR_IOCTL		(('s' << 24) | ('e' << 16) | ('n' << 8))
#define	SENSOR_IOCTL_SCALAR	(SENSOR_IOCTL | 0x02)

typedef struct sensor_ioctl_scalar {
	uint32_t	sis_unit;
	int32_t		sis_gran;
	uint32_t	sis_prec;
	uint32_t	sis_pad;
	int64_t		sis_value;
} sensor_ioctl_scalar_t;

static void
limit_privileges(void)
{
	priv_set_t *keep = priv_allocset();
	priv_set_t *held = priv_allocset();

	if (keep == NULL || held == NULL ||
	    getppriv(PRIV_PERMITTED, held) != 0) {
		perror("ksensor-read: privileges");
		exit(1);
	}
	priv_emptyset(keep);
	(void) priv_addset(keep, PRIV_FILE_DAC_READ);
	(void) priv_addset(keep, PRIV_SYS_DEVICES);
	/* open(2) of a device needs file_read, a basic privilege */
	(void) priv_addset(keep, PRIV_FILE_READ);
	/*
	 * Only what the process holds: run without the profile, it keeps
	 * file_read and the opens fail with EACCES, as for any user.
	 */
	priv_intersect(held, keep);
	priv_freeset(held);

	/*
	 * The permitted set limits the effective one; with the inherited
	 * set empty, nothing this process might exec gets anything.
	 */
	if (setppriv(PRIV_SET, PRIV_PERMITTED, keep) != 0 ||
	    setppriv(PRIV_SET, PRIV_EFFECTIVE, keep) != 0) {
		perror("ksensor-read: setppriv");
		exit(1);
	}
	priv_emptyset(keep);
	if (setppriv(PRIV_SET, PRIV_INHERITABLE, keep) != 0 ||
	    setppriv(PRIV_SET, PRIV_LIMIT, keep) != 0) {
		perror("ksensor-read: setppriv");
		exit(1);
	}
	priv_freeset(keep);
}

static void
drop_privileges(void)
{
	priv_set_t *none = priv_allocset();

	if (none == NULL)
		return;
	priv_emptyset(none);
	(void) priv_addset(none, PRIV_FILE_READ);
	(void) setppriv(PRIV_SET, PRIV_PERMITTED, none);
	priv_freeset(none);
}

/* A node or class name from readdir: no "." / ".." and no path parts. */
static int
plain_name(const char *name)
{
	return (name[0] != '.' && strchr(name, '/') == NULL);
}

static void
read_class(const char *class)
{
	char dir[PATH_MAX], path[PATH_MAX];
	struct dirent *de;
	DIR *d;

	if (snprintf(dir, sizeof (dir), "%s/%s", SENSOR_DIR, class) >=
	    (int)sizeof (dir) || (d = opendir(dir)) == NULL)
		return;
	while ((de = readdir(d)) != NULL) {
		sensor_ioctl_scalar_t sis;
		int fd;

		if (!plain_name(de->d_name) ||
		    snprintf(path, sizeof (path), "%s/%s", dir, de->d_name) >=
		    (int)sizeof (path))
			continue;
		if ((fd = open(path, O_RDONLY)) < 0) {
			(void) fprintf(stderr, "ksensor-read: %s: %s\n", path,
			    strerror(errno));
			continue;
		}
		(void) memset(&sis, 0, sizeof (sis));
		if (ioctl(fd, SENSOR_IOCTL_SCALAR, &sis) == 0) {
			(void) printf("%s/%s %u %d %lld\n", class, de->d_name,
			    sis.sis_unit, sis.sis_gran,
			    (long long)sis.sis_value);
		}
		(void) close(fd);
	}
	(void) closedir(d);
}

int
main(int argc, char **argv)
{
	struct dirent *de;
	DIR *d;

	(void) argv;
	if (argc != 1) {
		(void) fprintf(stderr, "usage: ksensor-read\n");
		return (2);
	}
	limit_privileges();

	if ((d = opendir(SENSOR_DIR)) == NULL) {
		drop_privileges();
		return (0);		/* no sensors on this machine */
	}
	while ((de = readdir(d)) != NULL) {
		if (plain_name(de->d_name))
			read_class(de->d_name);
	}
	(void) closedir(d);
	drop_privileges();
	return (fflush(stdout) == 0 ? 0 : 1);
}
