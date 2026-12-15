// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace idroid::v3d {

void enable(const char* dev_path);
bool active();
void set_panel_dims(uint32_t w, uint32_t h);

bool open_client();
void close_client();

int32_t call_method(uint32_t selector,
                    const std::vector<uint64_t>& scalars_in,
                    const std::string& struct_in,
                    std::vector<uint64_t>& scalars_out,
                    std::string& struct_out);

int32_t map_memory(uint32_t memory_type, uint64_t* addr_out, uint64_t* size_out);

}  // namespace idroid::v3d
