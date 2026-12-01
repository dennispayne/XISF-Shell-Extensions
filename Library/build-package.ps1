param(
    [Parameter(Mandatory = $true)]
    [string]$Version
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$library = Join-Path $root 'Xisf.Metadata.Native.vcxproj'
$package = Join-Path $root 'Xisf.Metadata.Native.csproj'
$consumer = Join-Path $root 'tests\PackageConsumer.vcxproj'
$config = Join-Path $root 'tests\NuGet.Config'
$packages = Join-Path $root 'artifacts\packages'
$packageCache = Join-Path $root 'artifacts\nuget-cache'
$testVersion = "0.0.1-test.$([guid]::NewGuid().ToString('N'))"

foreach ($configuration in @('Debug', 'Release')) {
    & msbuild $library /t:Rebuild "/p:Configuration=$configuration" /p:Platform=x64 /m /v:minimal /nologo
    if ($LASTEXITCODE -ne 0) { throw "Native library build failed: $configuration" }
}

& dotnet pack $package -c Release "-p:PackageVersion=$testVersion" -o $packages --nologo
if ($LASTEXITCODE -ne 0) { throw 'Test package creation failed' }

foreach ($configuration in @('Debug', 'Release')) {
    & msbuild $consumer /restore /t:Rebuild "/p:RestoreConfigFile=$config" "/p:RestorePackagesPath=$packageCache" `
        "/p:XisfTestPackageVersion=$testVersion" "/p:Configuration=$configuration" `
        /p:Platform=x64 /m /v:minimal /nologo
    if ($LASTEXITCODE -ne 0) { throw "Package consumer build failed: $configuration" }
    & (Join-Path $root "artifacts\consumer\x64\$configuration\PackageConsumer.exe")
    if ($LASTEXITCODE -ne 0) { throw "Package consumer test failed: $configuration" }
}

& dotnet pack $package -c Release "-p:PackageVersion=$Version" -o $packages --nologo
if ($LASTEXITCODE -ne 0) { throw 'Release package creation failed' }
