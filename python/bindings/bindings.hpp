#pragma once

#include <nanobind/nanobind.h>

/// Each file of this folder adds one part of the Python module _core.
void bind_session(nanobind::module_& m);
void bind_studies(nanobind::module_& m);
void bind_tools(nanobind::module_& m);
