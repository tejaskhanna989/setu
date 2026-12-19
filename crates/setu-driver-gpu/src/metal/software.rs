//! Intel GPUs no hardware Vulkan driver in the image opens (Haswell and
//! Broadwell, which ANV leaves to hasvk): the kernel driver (i915) still
//! binds and displays, and Mesa's lavapipe — a software Vulkan driver on
//! the CPU — serves the Metal device. Slow, but it draws where nothing
//! else in the image can.
use super::{
    abi::DeviceLocation,
    capabilities::Platform,
    intel::Refusal,
    open::{self, Admission, Attachment},
    vulkan::{
        PhysicalDeviceType,
        physical::{HeapLayout, Identity},
    },
};
use alloc::string::String;

/// ISL linear pitch alignment, as for ANV's devices (see intel.rs).
const LINEAR_ROW_ALIGNMENT: u64 = 16;
const LINEAR_OFFSET_ALIGNMENT: u64 = 16;
/// Sparse block size, as for ANV's devices.
const SPARSE_PAGE_BYTES: u64 = 64 << 10;

/// The software stack's admission: the Vulkan device must be a CPU device
/// (lavapipe), and the kernel driver's table must hold the bound GPU.
#[cfg(all(feature = "metal", feature = "i915-port"))]
pub const ADMISSION: Admission = Admission { admit };

#[cfg(all(feature = "metal", feature = "i915-port"))]
fn admit(
    identity: &Identity,
    device: u32,
    attachment: Attachment,
) -> Result<Platform, open::Refusal> {
    admit_software(identity, device, attachment).map_err(open::Refusal::Intel)
}

#[cfg(all(feature = "metal", feature = "i915-port"))]
pub fn admit_software(
    identity: &Identity,
    device: u32,
    attachment: Attachment,
) -> Result<Platform, Refusal> {
    if identity.device_type != PhysicalDeviceType::Cpu {
        return Err(Refusal::NotGpu(identity.device_type));
    }
    let platform = u16::try_from(device)
        .ok()
        .and_then(crate::i915::platform)
        .ok_or(Refusal::UnknownDevice { device })?;
    Ok(Platform {
        architecture: String::from(platform.name),
        location: DeviceLocation::BuiltIn,
        location_number: attachment.location_number,
        max_transfer_rate: 0,
        headless: false,
        removable: attachment.external,
        linear_row_alignment: LINEAR_ROW_ALIGNMENT,
        linear_offset_alignment: LINEAR_OFFSET_ALIGNMENT,
        sparse_page_bytes: SPARSE_PAGE_BYTES,
        heaps: HeapLayout::Disjoint,
    })
}

/// Lavapipe as linked into the image, under its own loader entry
/// (`xtask/src/gpu/nvk.rs`), with its NIR options
/// (`compat/mesa/lvp_nir_options.c`): the same documented fallbacks as
/// ANV's driver (submission on the caller, a refused submission loses the
/// device), and no first-submission check (there is no GPU to hang).
#[cfg(all(
    feature = "metal-linked",
    not(test),
    target_os = "uefi",
    setu_vulkan_swrast
))]
pub const DRIVER: super::native::Driver = {
    use super::native::{Driver, vk};
    use core::ffi::{c_char, c_void};
    unsafe extern "system" {
        fn lvp_icdGetInstanceProcAddr(
            instance: vk::Instance,
            name: *const c_char,
        ) -> vk::PFN_vkVoidFunction;
    }
    unsafe extern "C" {
        fn setu_lvp_nir_options(physical: vk::PhysicalDevice, stage: u32) -> *const c_void;
    }
    Driver {
        get_instance_proc_addr: lvp_icdGetInstanceProcAddr,
        nir_options: setu_lvp_nir_options,
        submit_thread: None,
        refusals: None,
        keep_lost: false,
        system_memory: None,
        check_first_submission: false,
    }
};
