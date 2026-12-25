using UnrealBuildTool;
using System;
using System.Diagnostics;
using System.IO;

public class JHProtocol : ModuleRules
{
	public JHProtocol(ReadOnlyTargetRules Target) : base(Target)
	{
		if (Target.Platform != UnrealTargetPlatform.Win64 || Target.Architecture != UnrealArch.X64)
		{
			throw new BuildException("JHProtocol의 현재 지원 대상은 Windows x64입니다.");
		}

		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		PublicDependencyModuleNames.Add("Core");
		PublicDependencyModuleNames.Add("Protobuf");

		// 공통 .proto 원본에서 UE 라이브러리와 동일한 버전의 protoc로 생성한다.
		string Protoc = Path.Combine(EngineDirectory, "Source/ThirdParty/Protobuf/30.0/bin/Win64/x64/Release/protoc.exe");
		string SchemaDir = Path.GetFullPath(Path.Combine(ModuleDirectory, "../../../Backend/Protocol"));
		string Generated = Path.GetFullPath(Path.Combine(ModuleDirectory, "../../Intermediate/JHProtocol"));
		string[] SchemaNames = { "Enum", "Struct", "Protocol" };
		ExternalDependencies.Add(Protoc);
		PublicIncludePaths.Add(Generated);

		if (!File.Exists(Protoc))
		{
			throw new BuildException("Protobuf 30.0 protoc를 찾을 수 없습니다: {0}", Protoc);
		}

		// 생성 옵션 변경 시에도 기존 생성 코드를 갱신한다.
		DateTime LatestInput = File.GetLastWriteTimeUtc(Protoc);
		DateTime RulesTime = File.GetLastWriteTimeUtc(Path.Combine(ModuleDirectory, "JHProtocol.Build.cs"));
		if (RulesTime > LatestInput)
		{
			LatestInput = RulesTime;
		}
		foreach (string Name in SchemaNames)
		{
			string Schema = Path.Combine(SchemaDir, Name + ".proto");
			if (!File.Exists(Schema))
			{
				throw new BuildException("공통 Protobuf 스키마를 찾을 수 없습니다: {0}", Schema);
			}
			ExternalDependencies.Add(Schema);
			DateTime SchemaTime = File.GetLastWriteTimeUtc(Schema);
			if (SchemaTime > LatestInput)
			{
				LatestInput = SchemaTime;
			}
		}

		string GenerationStamp = Path.Combine(Generated, "Generation.stamp");
		ExternalDependencies.Add(GenerationStamp);
		bool NeedsGeneration = !File.Exists(GenerationStamp) || File.GetLastWriteTimeUtc(GenerationStamp) < LatestInput;
		foreach (string Name in SchemaNames)
		{
			string Header = Path.Combine(Generated, Name + ".pb.h");
			string Source = Path.Combine(Generated, Name + ".pb.cc");
			ExternalDependencies.Add(Header);
			ExternalDependencies.Add(Source);
			if (!File.Exists(Header) || !File.Exists(Source)
				|| File.GetLastWriteTimeUtc(Header) < LatestInput
				|| File.GetLastWriteTimeUtc(Source) < LatestInput)
			{
				NeedsGeneration = true;
			}
		}

		if (NeedsGeneration)
		{
			Directory.CreateDirectory(Generated);
			File.Delete(GenerationStamp);
			ProcessStartInfo Info = new ProcessStartInfo(Protoc) { UseShellExecute = false, CreateNoWindow = true };
			Info.ArgumentList.Add("--proto_path=" + SchemaDir);
			Info.ArgumentList.Add("--cpp_out=dllexport_decl=JHPROTOCOL_API:" + Generated);
			foreach (string Name in SchemaNames)
			{
				Info.ArgumentList.Add(Path.Combine(SchemaDir, Name + ".proto"));
			}
			using Process Generator = Process.Start(Info) ?? throw new BuildException("protoc를 실행하지 못했습니다.");
			Generator.WaitForExit();
			if (Generator.ExitCode != 0)
			{
				throw new BuildException("공통 Protobuf 코드 생성 실패: {0}", Generator.ExitCode);
			}
			File.WriteAllText(GenerationStamp, string.Empty);
		}
	}
}
