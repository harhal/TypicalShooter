# ue/run.sh <enemy.json> <folder of new/export.py> import | abp | setup | check | shot | blueprints | tests [filter]
# Order for a new enemy: import abp setup check shot. CONTENT="/Game/Developers/EnemyProbe/{}" puts everything aside for a trial,
# REPLACE=1 writes over existing assets, ONLY=clips imports clips alone, SHOTS="Idle:0:0,Death:80:-40".
PROJ="${PROJ:-$(cygpath -m "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)")}"; export PROJ ENEMY="$(cygpath -m "$(realpath "$1")")" FBX="$(cygpath -m "$(realpath "$2")")" PYTHONDONTWRITEBYTECODE=1; H="$(cygpath -m "$(cd "$(dirname "$0")" && pwd)")"; s="$3"
export MSYS2_ENV_CONV_EXCL="CONTENT;MAP"   # Git Bash would turn /Game/... into a Windows path
UE="${UE:-/c/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64}"; P="$PROJ/TypicalShooter.uproject"; LOG="$FBX/ue_$s.log"; K=(-EnablePlugins=PythonScriptPlugin -unattended -nopause)
# one Unreal at a time: other work on this computer shares the project
busy="$(powershell.exe -NoProfile -Command "Get-CimInstance Win32_Process | ? { \$_.Name -match '^(UnrealEditor|LiveCodingConsole)' -or (\$_.Name -eq 'dotnet.exe' -and \$_.CommandLine -match 'UnrealBuildTool') } | % { \$_.Name + ' ' + \$_.ProcessId }" | tr -d '\r')"
[ -z "$busy" ] || { echo "STOPPED: Unreal is busy, wait for it, do not close it:"; echo "$busy"; exit 2; }
rm -f "$LOG"
# setup folds the collider dummy into the body and leaves redirectors of about 1 KB on disk; an import over it hangs for ever
drop_stub(){ local d f; d="$(python -c "import json,os;j=json.load(open(os.environ['ENEMY'],encoding='utf-8'));r=os.environ.get('CONTENT') or j['content'];print(os.environ['PROJ']+'/Content'+r.format('Meshes')[5:]+'/SKM_'+j['name']+'_Colliders')" | tr -d '\r')"
  for f in "$d.uasset" "${d}_PhysicsAsset.uasset"; do [ -f "$f" ] && [ "$(stat -c %s "$f")" -lt 4096 ] && rm "$f"; done; }
[ "$s" != import ] || drop_stub
case $s in
import|abp|setup|check) timeout 900 "$UE/UnrealEditor-Cmd.exe" "$P" -run=pythonscript -script="$H/$s.py" "${K[@]}" -NullRHI -abslog="$LOG" >/dev/null 2>&1;;
shot) timeout 900 "$UE/UnrealEditor.exe" "$P" -ExecCmds="py $H/shot.py" "${K[@]}" -RenderOffscreen -nosplash -abslog="$LOG" >/dev/null 2>&1;;
blueprints) timeout 1800 "$UE/UnrealEditor-Cmd.exe" "$P" -run=CompileAllBlueprints -unattended -nopause -NullRHI -abslog="$LOG" >/dev/null 2>&1; grep -E "Compiling Completed|LogBlueprint: Error" "$LOG" | cut -c1-300; exit;;
tests) timeout 1800 "$UE/UnrealEditor-Cmd.exe" "$P" "-ExecCmds=Automation RunTests ${4:-TypicalShooter.Enemies.};Quit" -unattended -nopause -NullRHI -abslog="$LOG" >/dev/null 2>&1; grep -c "Result={Success}" "$LOG" | sed 's/^/passed /'; grep -E "Result=\{(Fail|Error)" "$LOG" | cut -c1-300; exit;;
*) sed -n 2,4p "$0"; exit 1;; esac
grep -aE "ENEMY|LogPython: Error|error X|Fatal" "$LOG" | grep -av "LogInit: Display" | sed 's/^.*ENEMY //' | cut -c1-500 | awk '!seen[$0]++'
[ "$s" = setup ] && grep -aq "ENEMY DONE setup" "$LOG" && drop_stub
grep -aq "ENEMY DONE $s" "$LOG" && ! grep -aqE "ENEMY FAIL|DONE check, [1-9]" "$LOG" || { echo "STOPPED: $s did not finish clean, $LOG"; exit 1; }
