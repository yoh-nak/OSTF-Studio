param(
    [Parameter(Mandatory)] [string] $AppVersion,
    [Parameter(Mandatory)] [string] $BinaryVersion,
    [string] $AppExe = 'build/OSTFStudio_artefacts/Release/OSTF Studio.exe',
    [string] $OutputDir = 'dist',
    [string] $InnoCompiler = "${env:ProgramFiles(x86)}/Inno Setup 6/ISCC.exe",
    [string] $GmBundle = 'build/OSTFGMSoundModule_artefacts/Release/VST3/OSTF GM Sound Module.vst3',
    [string] $EffectsDir = 'build/StudioEffects/Release',
    [string] $Python = 'python',
    [switch] $ForDAW
)

$ErrorActionPreference = 'Stop'
$AppExe = (Get-Item -LiteralPath $AppExe).FullName
$InnoCompiler = (Get-Command $InnoCompiler -CommandType Application -ErrorAction Stop).Source
$OutputDir = (New-Item -Path $OutputDir -ItemType Directory -Force).FullName
$installer = Join-Path $PSScriptRoot 'OSTFStudio.iss'
$GmBundle = (Get-Item -LiteralPath $GmBundle -ErrorAction Stop).FullName
$EffectsDir = (Get-Item -LiteralPath $EffectsDir -ErrorAction Stop).FullName
$GmLicense = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '../../third_party/tinysoundfont/LICENSE.txt')).FullName
$Licenses = (Get-Item -LiteralPath (Join-Path (Split-Path -Parent $AppExe) 'Licenses') -ErrorAction Stop).FullName
if (!(Test-Path -LiteralPath (Join-Path $GmBundle 'Contents/x86_64-win/OSTF GM Sound Module.vst3') -PathType Leaf)) {
    throw "Missing Windows x64 GM Sound Module binary in $GmBundle"
}

$stage = (New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ('ostf-vst3-' + [guid]::NewGuid()))).FullName
$pluginSetup = Join-Path $stage 'OSTF-Studio-VST3-Setup.exe'
$migrationList = Join-Path $stage 'migrate.iss'
try {
    & $Python (Join-Path $PSScriptRoot '../plugin_choices.py') $stage $GmBundle $EffectsDir
    if ($LASTEXITCODE -ne 0) { throw 'Cannot generate plug-in choices' }
    $catalog = Get-Content -LiteralPath (Join-Path $stage 'plugins.json') -Raw | ConvertFrom-Json
    $fxBundles = @(foreach ($effect in $catalog) {
        if ($effect.code -eq 'Ogm1') { continue }
        $bundle = Join-Path $EffectsDir ($effect.name + '.vst3')
        $null = Get-Item -LiteralPath (Join-Path $bundle ("Contents/x86_64-win/" + $effect.name + ".vst3"))
        $null = Get-Item -LiteralPath (Join-Path $bundle 'Contents/Resources/Licenses/GPL-3.0.txt')
        $bundle
    })
    # Some persistent development trees also stage the GM bundle beside the effects.
    # Setup and the ZIP both use the separately validated GmBundle above.
    $gmName = Split-Path -Leaf $GmBundle
    $extra = Get-ChildItem -LiteralPath $EffectsDir -Force | Where-Object {
        $_.FullName -notin $fxBundles -and !($_.PSIsContainer -and $_.Name -eq $gmName)
    }
    if ($extra) { throw "Unexpected entries in ${EffectsDir}: $($extra.Name -join ', ')" }
    $migration = foreach ($plugin in $catalog) {
        $bundle = if ($plugin.code -eq 'Ogm1') { $GmBundle } else { Join-Path $EffectsDir ($plugin.name + '.vst3') }
        $name = Split-Path -Leaf $bundle
        $info = Get-Content -LiteralPath (Join-Path $bundle 'Contents/Resources/moduleinfo.json') -Raw
        if ($info -notmatch '"CID"\s*:\s*"([A-Fa-f0-9]{32})"') { throw "Missing VST3 class ID in $name" }
        $cid = $Matches[1]
        $legacy = if ($bundle -in $fxBundles) { 'OSTF Studio Effects\' } else { '' }
        "if Pos(',$($plugin.code),', ',' + InstalledSelection + ',') > 0 then MigrateBundle('$legacy', '$name', '$cid');"
    }
    Set-Content -LiteralPath $migrationList -Value $migration -Encoding ascii
    & $InnoCompiler "/DAppVersion=$AppVersion" "/DBinaryVersion=$BinaryVersion" "/DOutputDir=$stage" "/DGmBundle=$GmBundle" "/DEffectsDir=$EffectsDir" "/DReceiptDir=$stage" "/DHelperComponents=$stage/helper.iss" "/DPluginFiles=$stage/files.iss" (Join-Path $PSScriptRoot 'StudioVST3.iss')
    if ($LASTEXITCODE -ne 0) { throw "VST3 installer build failed: $LASTEXITCODE" }
    $nameArgs = @()
    if ($ForDAW) { $nameArgs += '/DDawFilename' }
    & $InnoCompiler @nameArgs "/DAppVersion=$AppVersion" "/DBinaryVersion=$BinaryVersion" "/DAppExe=$AppExe" "/DOutputDir=$OutputDir" "/DPluginSetup=$pluginSetup" "/DMigrationList=$migrationList" "/DGmLicense=$GmLicense" "/DLicenses=$Licenses" "/DPluginComponents=$stage/components.iss" "/DStudioDependency=$stage/studio-dependency.iss" "/DPluginSelection=$stage/selection.iss" "/DGroupLabels=$stage/groups.iss" $installer
    if ($LASTEXITCODE -ne 0) { throw "Application installer build failed: $LASTEXITCODE" }
} finally {
    foreach ($temporary in @($migrationList, $pluginSetup) + @(Get-ChildItem -LiteralPath $stage -Filter '*.lst' -File | Select-Object -ExpandProperty FullName) + @('components.iss','helper.iss','files.iss','selection.iss','studio-dependency.iss','groups.iss','plugins.json','maintenance.iss','receipts.iss','receipt-cleanup.iss' | ForEach-Object { Join-Path $stage $_ })) {
        if (Test-Path -LiteralPath $temporary -PathType Leaf) { Remove-Item -LiteralPath $temporary }
    }
    [IO.Directory]::Delete($stage)
}

if ($ForDAW) { return }
$portableZip = Join-Path $OutputDir 'OSTF_Studio_Windows_x64_Portable.zip'
Compress-Archive -LiteralPath (@($AppExe, $GmBundle, $GmLicense, $Licenses) + $fxBundles) -DestinationPath $portableZip -Force
