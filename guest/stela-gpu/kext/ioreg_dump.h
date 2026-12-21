/*
 * Periodic IORegistry report for a boot whose IOKit daemon cannot check in.
 *
 * The dump goes to the guest console with IOLog. setu.efi records every
 * console line into EFI/setu/boot.log on the stick, so the report is
 * readable on the host without mounting the guest's encrypted Data volume.
 */
#pragma once

#include <IOKit/IOService.h>

void setuStartIORegDump();

/*
 * Matches IOResources so the dump starts early in IOKit, independently of
 * whether the GPU accelerator personality ever matches on this boot.
 */
class SetuIOReg : public IOService {
	OSDeclareDefaultStructors(SetuIOReg);

public:
	bool start(IOService *provider) override;
};
