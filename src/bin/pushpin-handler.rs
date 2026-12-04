/*
 * Copyright (C) 2023-2026 Fastly, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

use clap::Parser;
use log::{debug, error, LevelFilter};
use pushpin::core::log::{ensure_init_simple_logger, get_simple_logger};
use pushpin::core::settings::{Settings, SettingsError};
use pushpin::handler::cliargs::{destroy_handler_cli_args, CliArgs};
use pushpin::handler::settings::ffi;
use std::convert::TryFrom;
use std::fs::OpenOptions;
use std::path::Path;
use std::process::ExitCode;

fn load_settings(args: &CliArgs, config_file: &str) -> Result<ffi::HandlerSettings, SettingsError> {
    let mut settings = Settings::load(Path::new(config_file))?;

    if let Some(ipc_prefix) = args.ipc_prefix.as_deref().filter(|p| !p.is_empty()) {
        settings.set_ipc_prefix(ipc_prefix);
    }

    if let Some(port_offset) = args.port_offset {
        let port_offset = i32::try_from(port_offset).map_err(|_| SettingsError::InvalidValue {
            key: "port-offset".to_string(),
            value: port_offset.to_string(),
            expected: "at most 2147483647",
        })?;

        settings.set_port_offset(port_offset);
    }

    ffi::HandlerSettings::from_settings(&settings)
}

fn main() -> ExitCode {
    let cli_args = CliArgs::parse().verify();

    let (output_file, file_error) = match cli_args.log_file.as_deref().filter(|f| !f.is_empty()) {
        Some(f) => match OpenOptions::new().create(true).append(true).open(f) {
            Ok(file) => (Some(file), None),
            Err(e) => (None, Some((f, e))),
        },
        None => (None, None),
    };

    ensure_init_simple_logger(output_file, false);

    // Allow all log levels globally so individual loggers can limit as they choose
    log::set_max_level(LevelFilter::Trace);

    let logger = get_simple_logger();

    log::set_logger(logger).unwrap();

    let level = match cli_args.log_level {
        0 => LevelFilter::Error,
        1 => LevelFilter::Warn,
        2 => LevelFilter::Info,
        3 => LevelFilter::Debug,
        4..=u32::MAX => LevelFilter::Trace,
    };

    logger.set_max_level(level);

    // Log any file opening error after initializing the logger
    if let Some((f, e)) = file_error {
        error!("failed to open log file {f}: {e}");
        return ExitCode::from(1);
    }

    debug!("starting...");

    let config_file = cli_args
        .config_file
        .clone()
        .expect("verify sets the config file");

    let settings = match load_settings(&cli_args, &config_file) {
        Ok(settings) => settings,
        Err(e) => {
            error!("failed to load config file {config_file}: {e}");
            return ExitCode::from(1);
        }
    };

    let cli_args_ffi = cli_args.to_ffi();

    let exit_code = unsafe {
        ffi::handler_init(
            &cli_args_ffi as *const _ as *const ffi::HandlerCliArgs,
            &settings,
        )
    };

    // Clean up the allocated memory
    unsafe { destroy_handler_cli_args(cli_args_ffi) };

    ExitCode::from(exit_code as u8)
}
