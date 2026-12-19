//! `cargo xtask dist`: the release `setu` with its matching `setu.efi`
//! embedded. The boot image builds first, from the pinned sources `gpu
//! fetch` checks out; `setu-cli`'s build script then embeds the file
//! `SETU_EFI` names. The embedded image carries no debug sections: setup
//! writes it beside the old one on the USB's 200 MiB EFI partition.
use crate::tools::{cargo, exec, root};
use anyhow::Result;

pub fn run() -> Result<()> {
    crate::boot::vram_cap(
        std::env::var_os(crate::boot::VRAM_CAP_VARIABLE).is_some(),
        true,
    )?;
    crate::preflight::run()?;
    crate::gpu::fetch::fetch(false)?;
    let built = crate::boot::build(true)?;
    let efi = built.with_file_name("setu-dist.efi");
    crate::boot::deploy_image(&built, &efi)?;
    let mut command = cargo();
    command
        .args(["build", "--release", "--locked", "-p", "setu-cli"])
        .env("SETU_EFI", &efi);
    crate::clang::toolset()?.apply(&mut command);
    exec(&mut command)?;
    let release = root().join("target/release");
    let executable = format!("setu{}", std::env::consts::EXE_SUFFIX);
    println!("{}", release.join(executable).display());
    println!("{}", efi.display());
    Ok(())
}
