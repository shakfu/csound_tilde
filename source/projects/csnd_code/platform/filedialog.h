// SPDX-License-Identifier: MIT
/* filedialog.h -- modal file panels. Main thread. Return a path or "".
 * filedialog.mm (macOS), filedialog_win.cpp (Windows). */

#pragma once

#include <string>

namespace csc {

std::string save_dialog(const std::string &default_name); /* .csd, .orc, .sco, .udo or .inc */
std::string open_dialog();                                 /* any file */

} // namespace csc
