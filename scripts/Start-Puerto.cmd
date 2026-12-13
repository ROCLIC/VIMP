@rem ROCLIC
@echo off
setlocal
set "vimpDir=%~dp0"
if not exist "%vimpDir%bin\vimp-server.exe" (
    echo Extrae el paquete de VIMP y abre Start-Puerto.cmd desde esa carpeta.
    pause
    exit /b 1
)

@rem ROCLIC
"%vimpDir%bin\vimp-server.exe" --world empty --config "%vimpDir%examples\scenarios\harbor\server.json" --resources "%vimpDir%examples\scenarios\harbor\resources" %*
set "vimpResult=%errorlevel%"
if not "%vimpResult%"=="0" pause
exit /b %vimpResult%
@rem ROCLIC
