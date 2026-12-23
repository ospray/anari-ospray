// Copyright 2026 Intel Corporation
// SPDX-License-Identifier: Apache-2.0

#pragma once

// ospray
#include "ospray/ospray_util.h"
// std
#include <vector>

namespace anari_ospray {

// Set object array param as owned copy (remove if empty); shared Data would
// reread handles at release, after source vector is freed.
template <typename T>
inline void setOwnedObjectArray(
    OSPObject o, const char *name, OSPDataType type, const std::vector<T> &v)
{
  if (v.empty()) {
    ospRemoveParam(o, name);
    return;
  }
  OSPData shared = ospNewSharedData1D(v.data(), type, v.size());
  OSPData owned = ospNewData1D(type, v.size());
  ospCopyData1D(shared, owned, 0);
  ospSetParam(o, name, OSP_DATA, &owned);
  ospRelease(shared);
  ospRelease(owned);
}

} // namespace anari_ospray
