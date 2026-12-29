// Sentinel-1 SAFE product metadata: manifest.safe + annotation + calibration + noise XML.
// Input = 4 sections separated by "\n@@@@\n": manifest, annotation, calibration, noise.
// Drives Sentinel1ImageMetadataInterface::Parse through its GDAL-metadata path (the same path
// upstream commit 1ca8550813 "Fix segmentation fault with some S1 products" changed).
#include <string>

#include "harness_common.h"
#include "otbMetadataSupplierInterface.h"
#include "otbSentinel1ImageMetadataInterface.h"
#include "otbImageMetadata.h"

namespace
{
// Mimics the GDAL supplier of an S1 measurement tiff: MISSION_ID + resource file path.
class FakeS1Supplier : public otb::MetadataSupplierInterface
{
public:
  explicit FakeS1Supplier(std::string file) : m_File(std::move(file)) {}
  std::string GetResourceFile(std::string const& = "") const override { return m_File; }
  std::string GetMetadataValue(std::string const& path, bool& hasValue, int = -1) const override
  {
    hasValue = (path == "MISSION_ID");
    return hasValue ? "S1A" : "";
  }
  int GetNbBands() const override { return 1; }
  unsigned int GetNumberOf(std::string const&) const override { return 0; }
  unsigned int GetAttributeId(std::string const&, std::string const&) const override { return 0; }

private:
  std::string m_File;
};
} // namespace

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  QuietOtb();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  auto parts = SplitSections(data, size, 4);
  ScratchDir dir;
  if (dir.path.empty())
    return 0;
  const std::string name = "s1a-iw-grd-vv-20200101t000000-20200101t000025-030000-037000-001";
  auto safe = dir.path / "S1A.SAFE";
  WriteFile(safe / "manifest.safe", parts[0]);
  WriteFile(safe / "annotation" / (name + ".xml"), parts[1]);
  WriteFile(safe / "annotation" / "calibration" / ("calibration-" + name + ".xml"), parts[2]);
  WriteFile(safe / "annotation" / "calibration" / ("noise-" + name + ".xml"), parts[3]);
  FakeS1Supplier supplier((safe / "measurement" / (name + ".tiff")).string());
  try
  {
    auto itf = otb::Sentinel1ImageMetadataInterface::New();
    itf->SetMetadataSupplierInterface(supplier);
    otb::ImageMetadata imd;
    itf->Parse(imd);
  }
  catch (const std::exception&)
  {
  }
  return 0;
}
