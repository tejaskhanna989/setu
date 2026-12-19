//! The `setu` binary's entry point: runs `setu_cli::main` and returns its
//! exit code.
fn main() -> std::process::ExitCode {
    setu_cli::main()
}
