Elk JavaScript engine 3.0.0
Upstream: https://github.com/cesanta/elk
Pinned source: 71a86fa2fef146696be9ae66715bf3f91d0a5f2c (master retrieved 2026-12-14).
License: AGPL-3.0 or commercial; this distribution uses AGPL-3.0. See LICENSE and LICENSE-AGPL-3.0.txt. Distributing a combined application requires compliance with AGPL source availability obligations.

Local changes: engine-parsed statement stepping; shared 5000 parser-operation budget and C stack baseline across nested js_eval; longjmp abort for bounds; host userdata; bounded decimal/exponent parser and six-decimal formatter to avoid unsupported Pebble floating-point libc formatting; bounded error formatter; embedded assertion handler disabled; signedness warnings corrected. Numeric display truncates to six fractional digits and uses [large number] beyond 1e15.

Supported Elk subset includes let, functions, objects, if/else, for, strict equality === and !==, numeric/string operations. Arrays, while, var, const, classes, exceptions, and full browser/Node APIs are unavailable. Functions are expressions (let f=function(...) {...};). Object properties should be declared in object literals before assignment. print and console.log are the only host functions; no host file/network API.

CodeRuntime retains caller-owned source for its entire run. Each start resets the context. Stop prevents subsequent statements; one statement is bounded by parser fuel and embedded 2800-byte stack allowance. Desktop sanitizer builds have a larger stack allowance for instrumented frames. Output is capped at 1023 bytes with an explicit truncation notice; object/function printing uses [object] to avoid recursive serialization.

Embedded stack allowance: 2800 bytes of evaluator growth on the native Emery 4096-byte app thread stack, reserving 1296 bytes for caller/event/native frames. Primary firmware: https://github.com/coredevices/PebbleOS/blob/main/pebble/src/process_management/app_manager.c (APP_STACK_NORMAL_SIZE). Generated SDK5.110 Emery metadata selects native stack sizing; legacy SDK2/3 stack sizing must not use this allowance.

Terminal REPL support adds `js_repl_begin`, restoring the global scope between bounded evaluations after an error while retaining heap-owned globals/functions. `cr_continue` uses statement stepping and fresh per-statement fuel/stack checks rather than unbounded `js_eval`. No upstream engine licensing terms are changed.
