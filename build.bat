@echo off
echo Operazione in corso...

:: 1. Compila il file di risorse inserendo l'icona in un oggetto compatibile
windres risorse.rc -o risorse.o

:: 2. Compila il codice C includendo l'oggetto risorse.o appena creato
gcc main.c risorse.o -o TheEndOf.exe -lgdi32 -lwinmm -mwindows

if %errorlevel% equ 0 (
    echo Successo! L'eseguibile ha ora la sua icona personalizzata. ✅
) else (
    echo Errore durante la compilazione! ❌
)

pause
