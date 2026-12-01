# Xisf.Metadata.Native

A native C++ library for reading XISF header metadata and looking up
constellations from a separately supplied catalog. The two APIs are independent:
metadata parsing works without a catalog or network access.

The package targets Windows x64, MSVC v145, and C++20. Use the dynamic MSVC
runtime (`/MD` in Release, `/MDd` in Debug). It provides Debug and Release
static libraries for MSBuild C++ projects using `PackageReference`.

The package is published to GitHub Packages, not nuget.org. Configure the
`https://nuget.pkg.github.com/dennispayne/index.json` NuGet source and
authenticate with a GitHub personal access token (classic) with `read:packages`
before restoring. GitHub Packages requires authentication even for public
packages. Do not commit credentials.

Add a reference to a published version in a C++ project:

```xml
<PackageReference Include="Xisf.Metadata.Native" Version="VERSION" />
```

GitHub initially publishes new packages as private. To make the package
available to other GitHub users, change its visibility in Package settings
after the first release.

```cpp
#include <XISFParser.h>
#include <ConstellationDB.h>

auto result = xisf::XISFParser::ParseFile("image.xisf");
if (result.ok()) {
    auto object = result.metadata.getFITSValue("OBJECT");
}

// Optional: the caller supplies the catalog file.
if (xisf::ConstellationDB::LoadFromCSV("constellations.csv")) {
    auto abbreviation = xisf::ConstellationDB::Identify(10.6847, 41.2692);
}
```

`ParseFile` reads the XISF preamble and XML header, not image pixels. The
lightweight metadata extractor is not a general XML validator or a complete
XISF implementation. `ParseXMLString` parses an already-loaded header.

Constellation data is not included or downloaded by the library. It accepts
the `B,raLowHours,raHighHours,decLowDegrees,abbreviation` and
`N,abbreviation,name` CSV rows used by this project. The caller is responsible
for supplying suitable, correctly ordered boundary data. `LoadFromCSV` replaces
process-wide lookup data only on success; a failed load leaves previous data
unchanged. Before a successful load, lookups return empty strings. Coordinates
passed to `Identify` are in degrees.
