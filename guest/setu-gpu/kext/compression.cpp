#include "compression.h"
#include "compression_policy.h"
#include "files.h"

#include <IOKit/IOLib.h>
#include <setu/compression.h>
#include <sys/errno.h>

void
setuTellNoCompression(vfs_context_t context, char *buffer)
{
	int length = 0;
	int error = setuReadFile(SETU_COMPRESSION_PREFERENCES_PATH, buffer, kSetuChunk, &length, context);
	if (!error && setu_compression_key_named(buffer, length, SETU_COMPRESSION_KEY)) {
		IOLog("SetuGPU: this GPU has no universal buffer compression; the global preferences name "
		      "%s already\n",
		    SETU_COMPRESSION_KEY);
		return;
	}
	// A list too long to read here, or none yet: the job looks for itself.
	if (error && error != ENOENT && error != EFBIG) {
		IOLog("SetuGPU: reading %s failed: %d\n", SETU_COMPRESSION_PREFERENCES_PATH, error);
	}
	error = setuStage(SETU_COMPRESSION_JOB_PATH, setu_compression_job, sizeof setu_compression_job,
	    setu_compression_job_sha256, 0644, context, buffer);
	if (error) {
		IOLog("SetuGPU: this GPU has no universal buffer compression; staging the job that sets %s "
		      "failed: %d\n",
		    SETU_COMPRESSION_KEY, error);
		return;
	}
	IOLog("SetuGPU: this GPU has no universal buffer compression; staged the job that sets %s in the "
	      "global preferences\n",
	    SETU_COMPRESSION_KEY);
}
