use std::{env, path::PathBuf, process::Command};

fn main() {
    let source = PathBuf::from("assets/show_logo/logo_anim.cpp");
    println!("cargo:rerun-if-changed={}", source.display());

    let out_dir = PathBuf::from(env::var_os("OUT_DIR").expect("Cargo did not set OUT_DIR"));
    let target = env::var("TARGET").expect("Cargo did not set TARGET");
    let executable = out_dir.join(if target.contains("windows") {
        "filebyte-logo.exe"
    } else {
        "filebyte-logo"
    });
    let compiler = env::var("CXX").unwrap_or_else(|_| "c++".to_owned());

    let mut command = Command::new(compiler);
    command.args(["-O2", "-std=c++17"]);
    if target.contains("windows") {
        command.arg("-static");
    }
    let status = command
        .arg(&source)
        .arg("-o")
        .arg(&executable)
        .status()
        .expect("failed to start a C++ compiler required for the logo animation");
    assert!(status.success(), "failed to compile the filebyte logo animation");

    println!("cargo:rustc-env=FILEBYTE_LOGO_BIN={}", executable.display());
}
