//! The `setu.efi` this `setu` installs: the boot image `cargo xtask dist`
//! embeds in it (see `build.rs`).
use anyhow::Result;
use std::path::PathBuf;

#[cfg(setu_boot_image)]
const IMAGE: &[u8] = include_bytes!(concat!(env!("OUT_DIR"), "/setu.efi"));

/// The embedded image, written where setup reads its inputs from.
#[cfg(setu_boot_image)]
pub(super) fn resolve() -> Result<PathBuf> {
    let directory = std::env::temp_dir().join("Setu");
    std::fs::create_dir_all(&directory)?;
    let path = directory.join("setu.efi");
    crate::efi::write_atomic(&path, IMAGE, false)?;
    Ok(path)
}

#[cfg(not(setu_boot_image))]
pub(super) fn resolve() -> Result<PathBuf> {
    anyhow::bail!(
        "this setu was built without its boot image: build it with `cargo xtask dist`, which \
         embeds it"
    )
}
