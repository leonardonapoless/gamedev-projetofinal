using UnrealBuildTool;
using System.Collections.Generic;

public class ProjetoFinalEditorTarget : TargetRules
{
	public ProjetoFinalEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.AddRange(new string[] { "ProjetoFinal", "ProjetoFinalEditor" });

		if (Target.Platform == UnrealTargetPlatform.Mac)
		{
			bOverrideBuildEnvironment = true;
			AdditionalCompilerArguments =
				"-fdelayed-template-parsing " +
				"-Wno-unknown-warning-option " +
				"-Wno-#warnings -Wno-error=#warnings " +
				"-Wno-deprecated-literal-operator -Wno-error=deprecated-literal-operator " +
				"-Wno-unused-but-set-variable -Wno-error=unused-but-set-variable " +
				"-Wno-bitwise-instead-of-logical " +
				"-Wno-deprecated-builtins " +
				"-Wno-single-bit-bitfield-constant-conversion " +
				"-Wno-invalid-unevaluated-string -Wno-error=invalid-unevaluated-string " +
				"-Wno-nan-infinity-disabled " +
				"-Wno-deprecated-declarations -Wno-error=deprecated-declarations";
			AdditionalLinkerArguments = " -Wl,-rpath,/usr/lib/swift";
		}
	}
}
