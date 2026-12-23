// Copyright 2022 Intel Corporation
// SPDX-License-Identifier: Apache-2.0

#include "Group.h"
#include "ospray_object_array.h"
// std
#include <iterator>

namespace anari_ospray {

Group::Group(OSPRayGlobalState *s)
    : Object(ANARI_GROUP, s),
      m_surfaceData(this),
      m_volumeData(this),
      m_lightData(this)
{
  m_osprayGroup = ospNewGroup();
}

Group::~Group()
{
  cleanup();
  ospRelease(m_osprayGroup);
  m_osprayGroup = nullptr;
}

bool Group::getProperty(const std::string_view &name,
    ANARIDataType type,
    void *ptr,
    uint64_t size,
    uint32_t flags)
{
  if (name == "bounds" && type == ANARI_FLOAT32_BOX3) {
    if (flags & ANARI_WAIT) {
      deviceState()->waitOnCurrentFrame();
      deviceState()->commitBuffer.flush();
      ospraySceneConstruct();
      ospraySceneCommit();
    }
    auto bounds = ospGetBounds(m_osprayGroup);
    std::memcpy(ptr, &bounds, std::min((size_t)size, sizeof(bounds)));
    return true;
  }

  return Object::getProperty(name, type, ptr, size, flags);
}

void Group::commitParameters()
{
  m_surfaceData = getParamObject<ObjectArray>("surface");
  m_volumeData = getParamObject<ObjectArray>("volume");
  m_lightData = getParamObject<ObjectArray>("light");
}

void Group::finalize()
{
  cleanup();
}

void Group::markFinalized()
{
  Object::markFinalized();
  deviceState()->objectUpdates.lastBLSReconstructSceneRequest =
      helium::newTimeStamp();
}

OSPGroup Group::osprayGroup() const
{
  return m_osprayGroup;
}

void Group::ospraySceneConstruct()
{
  const auto &state = *deviceState();
  if (m_objectUpdates.lastSceneConstruction
      > state.objectUpdates.lastBLSReconstructSceneRequest)
    return;

  reportMessage(
      ANARI_SEVERITY_DEBUG, "anari_ospray::Group rebuilding ospray scene");

  std::vector<OSPGeometricModel> geometricModels;
  std::vector<OSPVolumetricModel> volumetricModels;
  std::vector<OSPLight> lights;

  if (m_surfaceData) {
    std::for_each(m_surfaceData->handlesBegin(),
        m_surfaceData->handlesEnd(),
        [&](Object *o) {
          auto *s = (Surface *)o;
          if (s && s->isValid()) {
            if (!s->isFullyTransparent())
              geometricModels.push_back(s->osprayModel());
          } else {
            reportMessage(ANARI_SEVERITY_DEBUG,
                "anari_ospray::Group rejecting invalid surface(%p) in building BLS",
                s);
          }
        });
  }

  if (m_volumeData) {
    std::for_each(m_volumeData->handlesBegin(),
        m_volumeData->handlesEnd(),
        [&](Object *o) {
          auto *v = (Volume *)o;
          if (v && v->isValid())
            volumetricModels.push_back(v->osprayModel());
          else {
            reportMessage(ANARI_SEVERITY_DEBUG,
                "anari_ospray::Group rejecting invalid volume(%p) in building BLS",
                v);
          }
        });
  }

  if (m_lightData) {
    std::for_each(
        m_lightData->handlesBegin(), m_lightData->handlesEnd(), [&](Object *o) {
          auto *l = (Light *)o;
          if (l && l->isValid())
            lights.push_back(l->osprayLight());
          else {
            reportMessage(ANARI_SEVERITY_DEBUG,
                "anari_ospray::Group rejecting invalid light(%p) in building BLS",
                l);
          }
        });
  }

  auto g = osprayGroup();

  setOwnedObjectArray(g, "geometry", OSP_GEOMETRIC_MODEL, geometricModels);
  setOwnedObjectArray(g, "volume", OSP_VOLUMETRIC_MODEL, volumetricModels);
  setOwnedObjectArray(g, "light", OSP_LIGHT, lights);

  m_objectUpdates.lastSceneConstruction = helium::newTimeStamp();
  m_objectUpdates.lastSceneCommit = 0;
  ospraySceneCommit();
}

void Group::ospraySceneCommit()
{
  const auto &state = *deviceState();
  if (!m_osprayGroup
      || m_objectUpdates.lastSceneCommit
          > state.objectUpdates.lastBLSCommitSceneRequest)
    return;

  reportMessage(
      ANARI_SEVERITY_DEBUG, "anari_ospray::Group committing ospray group");

  ospCommit(m_osprayGroup);
  m_objectUpdates.lastSceneCommit = helium::newTimeStamp();
}

void Group::cleanup()
{
  m_objectUpdates.lastSceneConstruction = 0;
  m_objectUpdates.lastSceneCommit = 0;
}

} // namespace anari_ospray

OSPRAY_ANARI_TYPEFOR_DEFINITION(anari_ospray::Group *);
