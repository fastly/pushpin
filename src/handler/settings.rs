/*
 * Copyright (C) 2026 Fastly, Inc.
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

use crate::handler::cliargs::ffi::HandlerCliArgs;
use cxx::{type_id, ExternType};

// The C++ side gets the definition from cbindgen's header
unsafe impl ExternType for HandlerCliArgs {
    type Id = type_id!("ffi::HandlerCliArgs");
    type Kind = cxx::kind::Opaque;
}

/// cbindgen:ignore
#[cxx::bridge(namespace = "ffi")]
pub mod ffi {
    unsafe extern "C++" {
        include!("pushpin/src/handler/handlerinit.h");

        type HandlerCliArgs = crate::handler::cliargs::ffi::HandlerCliArgs;

        fn handler_init(args: &HandlerCliArgs) -> i32;
    }
}
