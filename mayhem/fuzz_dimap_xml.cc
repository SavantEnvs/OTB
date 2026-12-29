// DIMAP (SPOT/Pleiades) XML metadata: XMLMetadataSupplier + DimapMetadataHelper v1/v2/v3 + LUT parsers.
#include <string>

#include "harness_common.h"
#include "otbXMLMetadataSupplier.h"
#include "otbDimapMetadataHelper.h"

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
  auto xml = dir.path / "DIM_input.XML";
  WriteFile(xml, std::string(reinterpret_cast<const char*>(data), size));
  try
  {
    otb::XMLMetadataSupplier xms(xml.string());
    // XMLMetadataSupplier::PrintSelf() (otbXMLMetadataSupplier.cxx:354) derefs a null m_MetadataDic when the
    // XML did not parse; that debug helper is not called here (upstream bug, see PR notes).
    bool has = false;
    (void)xms.GetMetadataValue("Dimap_Document.Dataset_Id.DATASET_NAME", has);
    (void)xms.GetNumberOf("Dimap_Document.Data_Strip");
    {
      otb::DimapMetadataHelper h;
      h.ParseDimapV1(xms, "Dimap_Document.");
    }
    {
      otb::DimapMetadataHelper h;
      h.ParseDimapV2(xms);
    }
    {
      otb::DimapMetadataHelper h;
      h.ParseDimapV3(xms);
    }
    {
      otb::DimapMetadataHelper h;
      h.ParseLUT(xms);
    }
  }
  catch (const std::exception&)
  {
  }
  return 0;
}
