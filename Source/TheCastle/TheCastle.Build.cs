using System.IO;
using UnrealBuildTool;

public class TheCastle : ModuleRules
{
	public TheCastle(ReadOnlyTargetRules Target) : base(Target)
	{
		// Il core del gioco (Private/Core) e' C++ puro, senza header di Unreal:
		// niente PCH condivisi e niente unity build, cosi' le macro del codice
		// originale (TILE_*, LAST_LEVEL, ...) non si mescolano tra i file.
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		// Il thread di gioco viene chiuso con un'eccezione (vedi CastleHardware.cpp)
		bEnableExceptions = true;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "RHI", "RenderCore", "AudioExtensions" });

		// I dati del gioco (livelli, grafica V9990, musica PSG) vengono letti
		// direttamente dagli header C del progetto MSX: <repo>/data
		string DataDir = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", "..", "data"));
		PrivateIncludePaths.Add(DataDir);
	}
}
