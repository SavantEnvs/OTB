// Known-answer oracle for mayhem/test.sh: parses fixed inputs with OTB's metadata/filename parsers
// and prints the resulting values (compared to mayhem/test_expected.txt).
#include <iostream>
#include <string>

#include "harness_common.h"
#include "otbExtendedFilenameToReaderOptions.h"
#include "otbExtendedFilenameToWriterOptions.h"
#include "otbGeomMetadataSupplier.h"
#include "otbXMLMetadataSupplier.h"

int main()
{
  QuietOtb();
  ScratchDir dir;
  {
    auto r = otb::ExtendedFilenameToReaderOptions::New();
    r->SetExtendedFileName("image.tif?&geom=foo.geom&skipcarto=true&sdataidx=3&bands=1:3");
    std::cout << "reader.simple=" << r->SimpleFileNameIsSet() << "\n";
    std::cout << "reader.geom=" << r->GetExtGEOMFileName() << "\n";
    std::cout << "reader.skipcarto=" << r->GetSkipCarto() << "\n";
    std::cout << "reader.sdataidx=" << r->GetSubDatasetIndex() << "\n";
    std::cout << "reader.bands=" << r->GetBandRange() << "\n";
    auto w = otb::ExtendedFilenameToWriterOptions::New();
    w->SetExtendedFileName("out.tif?&writegeom=false&streaming:type=tiled");
    std::cout << "writer.simple=" << w->SimpleFileNameIsSet() << "\n";
  }
  {
    WriteFile(dir.path / "t.xml",
              "<root><a><b>hello</b><c>42</c></a><item id=\"x\">one</item><item id=\"y\">two</item></root>");
    otb::XMLMetadataSupplier xms((dir.path / "t.xml").string());
    bool has = false;
    std::cout << "xml.b=" << xms.GetMetadataValue("root.a.b", has) << " has=" << has << "\n";
    std::cout << "xml.c=" << xms.GetAs<int>("root.a.c") << "\n";
    std::cout << "xml.items=" << xms.GetNumberOf("root.item") << "\n";
    std::string missing = xms.GetMetadataValue("root.nope", has);
    std::cout << "xml.missing has=" << has << " len=" << missing.size() << "\n";
  }
  {
    WriteFile(dir.path / "t.geom", "number_lines: 123\nsupport_data.azimuth_spacing: 10.5\nsensor: SENTINEL-1A\n");
    otb::GeomMetadataSupplier gms((dir.path / "t.geom").string());
    bool has = false;
    std::cout << "geom.lines=" << gms.GetMetadataValue("number_lines", has) << " has=" << has << "\n";
    std::cout << "geom.spacing=" << gms.GetAs<double>("support_data.azimuth_spacing") << "\n";
    std::cout << "geom.sensor=" << gms.GetAs<std::string>("sensor") << "\n";
    std::cout << "geom.absent has=" << (gms.GetMetadataValue("zzz", has), has) << "\n";
  }
  return 0;
}
