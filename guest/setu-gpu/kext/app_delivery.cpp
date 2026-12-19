#include "app_delivery.h"
#include "files.h"

#include <IOKit/IOLib.h>
#include <setu/app.h>
#include <sys/errno.h>

#if SETU_APP_PRESENT

/* The longest identifier or version compared; longer ones are not Setu's. */
static const unsigned long kStringBytes = 64;

/* Fills `installed` from the app at SETU_APP_PATH, through `buffer`. */
static int
inspect(struct setu_app_installed *installed, char identifier[kStringBytes], char version[kStringBytes],
    vfs_context_t context, char *buffer)
{
	vnode_t app = NULLVP;
	int error = vnode_lookup(SETU_APP_PATH, VNODE_LOOKUP_NOFOLLOW, &app, context);
	if (error == ENOENT) {
		return 0;
	}
	if (error) {
		return error;
	}
	installed->present = 1;
	bool directory = vnode_isdir(app);
	vnode_put(app);
	if (!directory) {
		return 0;
	}
	int length = 0;
	error = setuReadFile(SETU_APP_PATH "/Contents/Info.plist", buffer, kSetuChunk, &length, context);
	if (error == ENOENT || error == EFBIG || error == ELOOP || error == EFTYPE) {
		return 0;
	}
	if (error) {
		return error;
	}
	installed->readable = setu_app_plist_string(buffer, length, "CFBundleIdentifier", identifier, kStringBytes) &&
	    setu_app_plist_string(buffer, length, "CFBundleShortVersionString", version, kStringBytes);
	installed->identifier = identifier;
	installed->version = version;
	if (!installed->readable) {
		return 0;
	}
	installed->files_match = 1;
	for (const setu_app_file &file : setu_app_files) {
		char path[256];
		int written = snprintf(path, sizeof path, "%s/%s", SETU_APP_PATH, file.path);
		if (written < 0 || size_t(written) >= sizeof path) {
			// `cargo xtask guest` refuses such paths; a cut one would never match.
			return ENAMETOOLONG;
		}
		bool same = false;
		error = setuMatches(path, file.sha256, file.length, context, buffer, &same);
		// Something else in the file's place (a link, a FIFO) differs.
		if (error && error != ENOENT && error != ELOOP && error != EFTYPE) {
			return error;
		}
		if (!same) {
			installed->files_match = 0;
			break;
		}
	}
	return 0;
}

const char *
setuDeliverApp(vfs_context_t context, char *buffer)
{
	struct setu_app_installed installed = {0, 0, "", "", 0};
	char identifier[kStringBytes] = "";
	char version[kStringBytes] = "";
	int error = inspect(&installed, identifier, version, context, buffer);
	if (error) {
		IOLog("SetuGPU: reading %s failed: %d; Setu.app is not staged\n", SETU_APP_PATH, error);
		return SETU_APP_FAILED_REPORT;
	}
	switch (setu_app_decide(&installed, SETU_APP_IDENTIFIER, SETU_APP_VERSION)) {
	case SETU_APP_CURRENT:
		IOLog("SetuGPU: Setu.app %s (%s) is current\n", SETU_APP_VERSION, SETU_APP_REVISION);
		return SETU_APP_CURRENT_REPORT;
	case SETU_APP_KEEP_NEWER:
		IOLog("SetuGPU: keeping the installed Setu.app %s, newer than this build's %s\n", version,
		    SETU_APP_VERSION);
		return SETU_APP_NEWER_REPORT;
	case SETU_APP_KEEP_FOREIGN:
		IOLog("SetuGPU: %s is not a Setu.app this build can compare; leaving it\n", SETU_APP_PATH);
		return SETU_APP_FOREIGN_REPORT;
	case SETU_APP_INSTALL:
		break;
	}
	// The archive first: the job installs only after this boot's report,
	// which follows both files' checks.
	error = setuStage(SETU_APP_ARCHIVE_PATH, setu_app_archive, sizeof setu_app_archive,
	    setu_app_archive_sha256, 0600, context, buffer);
	if (!error) {
		error = setuStage(SETU_APP_JOB_PATH, setu_app_job, sizeof setu_app_job, setu_app_job_sha256, 0644,
		    context, buffer);
	}
	if (error) {
		IOLog("SetuGPU: staging Setu.app failed: %d\n", error);
		return SETU_APP_FAILED_REPORT;
	}
	IOLog("SetuGPU: staged Setu.app %s (%s) for its install job\n", SETU_APP_VERSION, SETU_APP_REVISION);
	return SETU_APP_STAGED;
}

#else

const char *
setuDeliverApp(vfs_context_t, char *)
{
	IOLog("SetuGPU: this setu.efi carries no Setu.app; nothing is installed or changed\n");
	return SETU_APP_ABSENT_REPORT;
}

#endif
