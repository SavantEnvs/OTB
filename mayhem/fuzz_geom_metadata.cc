// OSSIM-style .geom key/value files: GeomMetadataSupplier, RPC/GCP extraction, and the
// Dimap/Ossim geom parser built on it.
#include <string>

#include "harness_common.h"
#include "otbGeomMetadataSupplier.h"
#include "otbDimapMetadataHelper.h"
#include "otbImageMetadata.h"

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  QuietOtb();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  ScratchDir dir;
  if (dir.path.empty())
    return 0;
  auto geom = dir.path / "input.geom";
  WriteFile(geom, std::string(reinterpret_cast<const char*>(data), size));
  try
  {
    otb::GeomMetadataSupplier gms(geom.string());
    (void)gms.PrintSelf();
    bool has = false;
    (void)gms.GetMetadataValue("support_data.first_line_time", has);
    (void)gms.GetNumberOf("support_data");
    (void)gms.GetNbBands();
    otb::ImageMetadata imd;
    gms.FetchRPC(imd);
    gms.FetchGCP(imd);
    otb::DimapMetadataHelper helper;
    helper.ParseGeom(gms);
  }
  catch (const std::exception&)
  {
  }
  return 0;
}
