use std::ffi::OsStr;
use std::path::{Path, PathBuf};

use crate::error::{AppError, AppResult};

const GUI_BIN_NAME: &str = "tmper-gui";

/// Resolve the `tmper-gui` executable path from explicit override, sibling
/// binary, repo `gui/build/tmper-gui`, or `PATH`.
pub fn find_gui_binary() -> Option<PathBuf> {
    let env_override = std::env::var_os("TMPER_GUI_BIN").map(PathBuf::from);
    let current_exe = std::env::current_exe().ok();
    let manifest_dir = option_env!("CARGO_MANIFEST_DIR").map(PathBuf::from);
    let path_env = std::env::var_os("PATH");
    resolve_gui_binary(
        env_override.as_deref(),
        current_exe.as_deref(),
        manifest_dir.as_deref(),
        path_env.as_deref(),
    )
}

fn is_executable_file(path: &Path) -> bool {
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        path.is_file()
            && std::fs::metadata(path)
                .map(|meta| meta.permissions().mode() & 0o111 != 0)
                .unwrap_or(false)
    }
    #[cfg(not(unix))]
    {
        path.is_file()
    }
}

fn resolve_gui_binary(
    env_override: Option<&Path>,
    current_exe: Option<&Path>,
    manifest_dir: Option<&Path>,
    path_env: Option<&OsStr>,
) -> Option<PathBuf> {
    if let Some(override_path) = env_override.filter(|p| !p.as_os_str().is_empty()) {
        if is_executable_file(override_path) {
            return Some(override_path.to_path_buf());
        }
    }

    if let Some(exe) = current_exe {
        if let Some(dir) = exe.parent() {
            let sibling = dir.join(GUI_BIN_NAME);
            if is_executable_file(&sibling) {
                return Some(sibling);
            }
        }

        let mut dir = exe.parent();
        while let Some(ancestor) = dir {
            let candidate = ancestor.join("gui").join("build").join(GUI_BIN_NAME);
            if is_executable_file(&candidate) {
                return Some(candidate);
            }
            dir = ancestor.parent();
        }
    }

    if let Some(root) = manifest_dir {
        let candidate = root.join("gui").join("build").join(GUI_BIN_NAME);
        if is_executable_file(&candidate) {
            return Some(candidate);
        }
    }

    if let Some(paths) = path_env {
        for dir in std::env::split_paths(paths) {
            let candidate = dir.join(GUI_BIN_NAME);
            if is_executable_file(&candidate) {
                return Some(candidate);
            }
        }
    }

    None
}

/// Launch the native KDE GUI detached so closing the calling terminal or GUI
/// window never terminates the background daemon.
pub fn launch_gui(file: Option<PathBuf>) -> AppResult<()> {
    let gui_bin = find_gui_binary().ok_or_else(|| {
        AppError::Config(
            "tmper-gui binary not found. Build it first with: ./scripts/build_gui.sh".into(),
        )
    })?;

    let mut command = std::process::Command::new(&gui_bin);
    if let Ok(exe) = std::env::current_exe() {
        command.arg("--daemon-bin").arg(exe);
    }
    if let Some(path) = file {
        let resolved = std::fs::canonicalize(&path).unwrap_or(path);
        command.arg(resolved);
    }

    command
        .stdin(std::process::Stdio::null())
        .stdout(std::process::Stdio::null())
        .stderr(std::process::Stdio::null());

    #[cfg(unix)]
    {
        use std::os::unix::process::CommandExt;
        unsafe {
            command.pre_exec(|| {
                if libc::setsid() == -1 {
                    return Err(std::io::Error::last_os_error());
                }
                Ok(())
            });
        }
    }

    command.spawn().map_err(|e| {
        AppError::Config(format!(
            "Failed to launch KDE GUI ({}): {e}",
            gui_bin.display()
        ))
    })?;
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::ffi::OsString;

    fn make_exec(path: &Path) {
        if let Some(parent) = path.parent() {
            std::fs::create_dir_all(parent).unwrap();
        }
        std::fs::write(path, "#!/bin/sh\nexit 0\n").unwrap();
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            let mut perms = std::fs::metadata(path).unwrap().permissions();
            perms.set_mode(0o755);
            std::fs::set_permissions(path, perms).unwrap();
        }
    }

    #[test]
    fn gui_binary_discovery_respects_priority_order() {
        let root = std::env::temp_dir().join(format!("tmper-gui-find-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let override_bin = root.join("override/tmper-gui");
        let exe = root.join("target/release/tmper");
        let sibling = root.join("target/release/tmper-gui");
        let repo_build = root.join("gui/build/tmper-gui");
        let path_bin = root.join("path/tmper-gui");

        make_exec(&path_bin);
        make_exec(&repo_build);
        assert_eq!(
            resolve_gui_binary(
                None,
                Some(&exe),
                Some(&root),
                Some(OsString::from(root.join("path")).as_os_str()),
            ),
            Some(repo_build.clone())
        );

        make_exec(&sibling);
        assert_eq!(
            resolve_gui_binary(
                None,
                Some(&exe),
                Some(&root),
                Some(OsString::from(root.join("path")).as_os_str()),
            ),
            Some(sibling.clone())
        );

        make_exec(&override_bin);
        assert_eq!(
            resolve_gui_binary(
                Some(&override_bin),
                Some(&exe),
                Some(&root),
                Some(OsString::from(root.join("path")).as_os_str()),
            ),
            Some(override_bin)
        );

        let _ = std::fs::remove_dir_all(&root);
    }

    #[test]
    fn gui_binary_falls_back_to_path_when_local_bins_absent() {
        let root = std::env::temp_dir().join(format!("tmper-gui-path-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&root);
        let path_dir = root.join("bin");
        let path_bin = path_dir.join("tmper-gui");
        make_exec(&path_bin);

        let found = resolve_gui_binary(
            None,
            Some(&root.join("elsewhere/tmper")),
            None,
            Some(path_dir.as_os_str()),
        );
        assert_eq!(found, Some(path_bin));

        let _ = std::fs::remove_dir_all(&root);
    }
}
