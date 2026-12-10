[CmdletBinding()]
param(
    [ValidateSet('x64')]
    [string] $Target = 'x64',
    [ValidateSet('Debug', 'RelWithDebInfo', 'Release', 'MinSizeRel')]
    [string] $Configuration = 'RelWithDebInfo'
)

$ErrorActionPreference = 'Stop'

if ( $DebugPreference -eq 'Continue' ) {
    $VerbosePreference = 'Continue'
    $InformationPreference = 'Continue'
}

if ( $env:CI -eq $null ) {
    throw "Package-Windows.ps1 requires CI environment"
}

if ( ! ( [System.Environment]::Is64BitOperatingSystem ) ) {
    throw "Packaging script requires a 64-bit system to build and run."
}

if ( $PSVersionTable.PSVersion -lt '7.2.0' ) {
    Write-Warning 'The packaging script requires PowerShell Core 7. Install or upgrade your PowerShell version: https://aka.ms/pscore6'
    exit 2
}

function Package {
    trap {
        Write-Error $_
        exit 2
    }

    $ScriptHome = $PSScriptRoot
    $ProjectRoot = Resolve-Path -Path "$PSScriptRoot/../.."
    $BuildSpecFile = "${ProjectRoot}/buildspec.json"

    $UtilityFunctions = Get-ChildItem -Path $PSScriptRoot/utils.pwsh/*.ps1 -Recurse

    foreach( $Utility in $UtilityFunctions ) {
        Write-Debug "Loading $($Utility.FullName)"
        . $Utility.FullName
    }

    $BuildSpec = Get-Content -Path ${BuildSpecFile} -Raw | ConvertFrom-Json
    $ProductName = $BuildSpec.name
    $ProductVersion = $BuildSpec.version

    $OutputName = "${ProductName}-${ProductVersion}-windows-${Target}"

    $RemoveArgs = @{
        ErrorAction = 'SilentlyContinue'
        Path = @(
            "${ProjectRoot}/release/${ProductName}-*-windows-*.zip"
        )
    }

    Remove-Item @RemoveArgs

    Log-Group "Archiving ${ProductName}..."
    $StageDir = Join-Path -Path ([System.IO.Path]::GetTempPath()) -ChildPath "${OutputName}-stage"
    Remove-Item -Recurse -Force -ErrorAction 'SilentlyContinue' -Path $StageDir
    New-Item -ItemType Directory -Force -Path "${StageDir}/${ProductName}" | Out-Null

    Copy-Item -Recurse -Force `
        -Path "${ProjectRoot}/release/${Configuration}/${ProductName}/*" `
        -Destination "${StageDir}/${ProductName}"
    Get-ChildItem -Recurse -File -Filter '*.pdb' -Path "${StageDir}/${ProductName}" | Remove-Item -Force

    foreach ( $HelperFile in @('install.bat', 'uninstall.bat', 'ANLEITUNG-WINDOWS.txt') ) {
        $RawText = Get-Content -Raw -Encoding UTF8 -Path "${ProjectRoot}/packaging/windows/${HelperFile}"
        $CrLfText = ($RawText -replace "`r?`n", "`r`n")
        [System.IO.File]::WriteAllText(
            "${StageDir}/${HelperFile}",
            $CrLfText,
            (New-Object System.Text.UTF8Encoding($false))
        )
    }
    Copy-Item -Force -Path "${ProjectRoot}/LICENSE" -Destination "${StageDir}/LICENSE"

    $CompressArgs = @{
        Path = (Get-ChildItem -Path $StageDir)
        CompressionLevel = 'Optimal'
        DestinationPath = "${ProjectRoot}/release/${OutputName}.zip"
        Verbose = ($Env:CI -ne $null)
    }
    Compress-Archive -Force @CompressArgs
    Remove-Item -Recurse -Force -ErrorAction 'SilentlyContinue' -Path $StageDir
    Log-Group
}

Package
