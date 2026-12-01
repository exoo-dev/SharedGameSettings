// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "Storage/SharedUserPreferencesSubsystem.h"

#include "Core/SharedGameSettingsDeveloperSettings.h"
#include "Dom/JsonObject.h"
#include "Engine/LocalPlayer.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlatformFeatures.h"
#include "SaveGameSystem.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "SharedGameSettingsLog.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedUserPreferencesSubsystem)

namespace SharedUserPreferencesPrivate
{
	constexpr float DeferredSaveDelaySeconds = 1.0f;
	const TCHAR* VersionField = TEXT("_version");
	constexpr int32 CurrentVersion = 1;

	ISaveGameSystem* GetSaveGameSystem()
	{
		return IPlatformFeaturesModule::Get().GetSaveGameSystem();
	}

	FString GetSaveSlotName()
	{
		const USharedGameSettingsDeveloperSettings* Settings = GetDefault<USharedGameSettingsDeveloperSettings>();
		return (Settings && !Settings->PreferencesSaveSlotName.IsEmpty())
			? Settings->PreferencesSaveSlotName
			: TEXT("UserPreferences");
	}

	/** The platform save system stores raw bytes, so the document travels as UTF-8 JSON text. */
	TArray<uint8> ToBytes(const FString& Contents)
	{
		const FTCHARToUTF8 Converter(*Contents);
		return TArray<uint8>(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length());
	}

	FString FromBytes(const TArray<uint8>& Bytes)
	{
		const FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Converter.Length(), Converter.Get());
	}
}

void USharedUserPreferencesSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureLoaded();
}

void USharedUserPreferencesSubsystem::Deinitialize()
{
	if (DeferredSaveHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(DeferredSaveHandle);
		DeferredSaveHandle.Reset();
	}
	Flush();
	Super::Deinitialize();
}

FString USharedUserPreferencesSubsystem::GetFilePath()
{
	const USharedGameSettingsDeveloperSettings* Settings = GetDefault<USharedGameSettingsDeveloperSettings>();

	const ESharedPreferencesStorageLocation Location = Settings
		? Settings->PreferencesStorageLocation
		: ESharedPreferencesStorageLocation::UserSettings;

	FString RelativePath = (Settings && !Settings->PreferencesRelativeFilePath.IsEmpty())
		? Settings->PreferencesRelativeFilePath
		: TEXT("UserPreferences.json");

	FString BaseDir;
	if (Location == ESharedPreferencesStorageLocation::UserSettings)
	{
		BaseDir = FString(FPlatformProcess::UserSettingsDir());
		if (!BaseDir.IsEmpty())
		{
			BaseDir = BaseDir / FApp::GetProjectName();
		}
	}

	// Fall back to the project Saved dir (also covers platforms with no user settings dir).
	if (BaseDir.IsEmpty())
	{
		BaseDir = FPaths::ProjectSavedDir();
	}

	return BaseDir / RelativePath;
}

bool USharedUserPreferencesSubsystem::UsesPlatformSave()
{
	const USharedGameSettingsDeveloperSettings* Settings = GetDefault<USharedGameSettingsDeveloperSettings>();
	return Settings && Settings->PreferencesStorageLocation == ESharedPreferencesStorageLocation::PlatformSave;
}

bool USharedUserPreferencesSubsystem::ReadDocument(FString& OutContents) const
{
	if (!UsesPlatformSave())
	{
		return FFileHelper::LoadFileToString(OutContents, *GetFilePath());
	}

	ISaveGameSystem* SaveSystem = SharedUserPreferencesPrivate::GetSaveGameSystem();
	const ULocalPlayer* LocalPlayer = GetLocalPlayer<ULocalPlayer>();
	if (!SaveSystem || !LocalPlayer)
	{
		return false;
	}

	const FString SlotName = SharedUserPreferencesPrivate::GetSaveSlotName();
	const int32 UserIndex = LocalPlayer->GetPlatformUserIndex();
	if (!SaveSystem->DoesSaveGameExist(*SlotName, UserIndex))
	{
		return false;
	}

	TArray<uint8> Bytes;
	if (!SaveSystem->LoadGame(false, *SlotName, UserIndex, Bytes))
	{
		UE_LOG(LogSharedGameSettings, Warning, TEXT("User preferences failed to load save slot '%s'."), *SlotName);
		return false;
	}

	OutContents = SharedUserPreferencesPrivate::FromBytes(Bytes);
	return true;
}

void USharedUserPreferencesSubsystem::EnsureLoaded() const
{
	if (bLoaded)
	{
		return;
	}
	bLoaded = true;

	Root = MakeShared<FJsonObject>();

	FString Contents;
	if (ReadDocument(Contents))
	{
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Contents);
		TSharedPtr<FJsonObject> Parsed;
		if (FJsonSerializer::Deserialize(Reader, Parsed) && Parsed.IsValid())
		{
			Root = Parsed;
		}
	}

	// Reserved for future migrations based on SharedUserPreferencesPrivate::VersionField.
	Root->SetNumberField(SharedUserPreferencesPrivate::VersionField, SharedUserPreferencesPrivate::CurrentVersion);
}

bool USharedUserPreferencesSubsystem::SerializeDocument(FString& OutContents) const
{
	if (!Root.IsValid())
	{
		return false;
	}

	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutContents);
	return FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);
}

bool USharedUserPreferencesSubsystem::HasKey(FName Key) const
{
	EnsureLoaded();
	return Root->HasField(Key.ToString());
}

float USharedUserPreferencesSubsystem::GetNumber(FName Key, float DefaultValue) const
{
	EnsureLoaded();
	double Value = 0.0;
	return Root->TryGetNumberField(Key.ToString(), Value) ? static_cast<float>(Value) : DefaultValue;
}

void USharedUserPreferencesSubsystem::SetNumber(FName Key, float Value)
{
	EnsureLoaded();
	Root->SetNumberField(Key.ToString(), Value);
	MarkDirty();
}

bool USharedUserPreferencesSubsystem::GetBool(FName Key, bool bDefaultValue) const
{
	EnsureLoaded();
	bool bValue = false;
	return Root->TryGetBoolField(Key.ToString(), bValue) ? bValue : bDefaultValue;
}

void USharedUserPreferencesSubsystem::SetBool(FName Key, bool bValue)
{
	EnsureLoaded();
	Root->SetBoolField(Key.ToString(), bValue);
	MarkDirty();
}

FString USharedUserPreferencesSubsystem::GetString(FName Key, const FString& DefaultValue) const
{
	EnsureLoaded();
	FString Value;
	return Root->TryGetStringField(Key.ToString(), Value) ? Value : DefaultValue;
}

void USharedUserPreferencesSubsystem::SetString(FName Key, const FString& Value)
{
	EnsureLoaded();
	Root->SetStringField(Key.ToString(), Value);
	MarkDirty();
}

void USharedUserPreferencesSubsystem::RemoveKey(FName Key)
{
	EnsureLoaded();
	if (Root->HasField(Key.ToString()))
	{
		Root->RemoveField(Key.ToString());
		MarkDirty();
	}
}

void USharedUserPreferencesSubsystem::MarkDirty()
{
	bDirty = true;

	const USharedGameSettingsDeveloperSettings* Settings = GetDefault<USharedGameSettingsDeveloperSettings>();
	if (Settings && Settings->PreferencesFlushMode == ESharedPreferencesFlushMode::Immediate)
	{
		SaveNow();
		return;
	}

	if (DeferredSaveHandle.IsValid())
	{
		return;
	}

	DeferredSaveHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &USharedUserPreferencesSubsystem::HandleDeferredSave),
		SharedUserPreferencesPrivate::DeferredSaveDelaySeconds);
}

bool USharedUserPreferencesSubsystem::HandleDeferredSave(float /*DeltaTime*/)
{
	DeferredSaveHandle.Reset();
	SaveNow();
	return false; // one-shot
}

void USharedUserPreferencesSubsystem::SaveNow()
{
	if (!bDirty)
	{
		return;
	}

	if (UsesPlatformSave())
	{
		SavePlatformAsync();
	}
	else
	{
		Flush();
	}
}

void USharedUserPreferencesSubsystem::SavePlatformAsync()
{
	ISaveGameSystem* SaveSystem = SharedUserPreferencesPrivate::GetSaveGameSystem();
	const ULocalPlayer* LocalPlayer = GetLocalPlayer<ULocalPlayer>();
	FString Contents;
	if (!SaveSystem || !LocalPlayer || !SerializeDocument(Contents))
	{
		UE_LOG(LogSharedGameSettings, Warning, TEXT("User preferences kept changes in memory: the platform save system is unavailable."));
		return;
	}

	// The snapshot is taken now; a failure marks the store dirty again so the next save retries it.
	bDirty = false;
	++PendingPlatformSaves;

	const TSharedRef<const TArray<uint8>> Bytes = MakeShared<TArray<uint8>>(SharedUserPreferencesPrivate::ToBytes(Contents));
	SaveSystem->SaveGameAsync(false, *SharedUserPreferencesPrivate::GetSaveSlotName(), LocalPlayer->GetPlatformUserId(), Bytes,
		[WeakThis = TWeakObjectPtr<USharedUserPreferencesSubsystem>(this)](const FString& SlotName, FPlatformUserId, bool bSuccess)
		{
			if (USharedUserPreferencesSubsystem* Self = WeakThis.Get())
			{
				--Self->PendingPlatformSaves;
				if (!bSuccess)
				{
					Self->bDirty = true;
				}
			}

			if (!bSuccess)
			{
				UE_LOG(LogSharedGameSettings, Warning, TEXT("User preferences failed to save slot '%s'."), *SlotName);
			}
		});
}

void USharedUserPreferencesSubsystem::Flush()
{
	if (!bDirty || !Root.IsValid())
	{
		return;
	}

	if (UsesPlatformSave())
	{
		// A blocking save would race a background save to the same slot. The engine runs its async
		// saves in order, so queueing behind them keeps the newest document last.
		if (PendingPlatformSaves > 0)
		{
			SavePlatformAsync();
			return;
		}

		ISaveGameSystem* SaveSystem = SharedUserPreferencesPrivate::GetSaveGameSystem();
		const ULocalPlayer* LocalPlayer = GetLocalPlayer<ULocalPlayer>();
		FString Contents;
		if (!SaveSystem || !LocalPlayer || !SerializeDocument(Contents))
		{
			UE_LOG(LogSharedGameSettings, Warning, TEXT("User preferences could not save changes: the platform save system is unavailable."));
			return;
		}

		const FString SlotName = SharedUserPreferencesPrivate::GetSaveSlotName();
		if (SaveSystem->SaveGame(false, *SlotName, LocalPlayer->GetPlatformUserIndex(), SharedUserPreferencesPrivate::ToBytes(Contents)))
		{
			bDirty = false;
		}
		else
		{
			UE_LOG(LogSharedGameSettings, Warning, TEXT("User preferences failed to save slot '%s'."), *SlotName);
		}
		return;
	}

	FString Output;
	if (!SerializeDocument(Output))
	{
		return;
	}

	// Atomic write: serialize to a temp file, then rename over the target.
	const FString Path = GetFilePath();
	const FString TempPath = Path + TEXT(".tmp");
	if (FFileHelper::SaveStringToFile(Output, *TempPath)
		&& IFileManager::Get().Move(*Path, *TempPath, /*bReplace*/ true))
	{
		bDirty = false;
	}
	else
	{
		UE_LOG(LogSharedGameSettings, Warning, TEXT("User preferences failed to save '%s'."), *Path);
	}
}
