// The "file.tif?&key=value&..." extended filename syntax, reader and writer option parsers.
#include <string>

#include "harness_common.h"
#include "otbExtendedFilenameToReaderOptions.h"
#include "otbExtendedFilenameToWriterOptions.h"

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
  QuietOtb();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  std::string name(reinterpret_cast<const char*>(data), size);
  try
  {
    auto r = otb::ExtendedFilenameToReaderOptions::New();
    r->SetExtendedFileName(name);
    (void)r->SimpleFileNameIsSet();
    if (r->ExtGEOMFileNameIsSet())
      (void)r->GetExtGEOMFileName();
    if (r->SubDatasetIndexIsSet())
      (void)r->GetSubDatasetIndex();
    if (r->ResolutionFactorIsSet())
      (void)r->GetResolutionFactor();
    (void)r->GetSkipCarto();
    (void)r->GetSkipGeom();
    (void)r->GetSkipRpcTag();
    if (r->BandRangeIsSet())
      (void)r->GetBandRange();
    auto w = otb::ExtendedFilenameToWriterOptions::New();
    w->SetExtendedFileName(name);
    (void)w->SimpleFileNameIsSet();
  }
  catch (const std::exception&)
  {
  }
  return 0;
}
