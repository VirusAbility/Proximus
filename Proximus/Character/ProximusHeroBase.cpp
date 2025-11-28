// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProximusHeroBase.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"

#include "Proximus/AbilitySystem/ProximusAttributeSet.h"
#include "Proximus/Components/ProximusHealthComponent.h"
#include "Proximus/Components/ProximusTeamComponent.h"
#include "Proximus/Components/ProximusRespawnComponent.h"
#include "Proximus/AbilitySystem/ProximusGameplayAbility.h"

AProximusHeroBase::AProximusHeroBase()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// Create Ability System Component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Create Attribute Set
	AttributeSet = CreateDefaultSubobject<UProximusAttributeSet>(TEXT("AttributeSet"));

	// Create Health Component
	HealthComponent = CreateDefaultSubobject<UProximusHealthComponent>(TEXT("HealthComponent"));

	// Create Team Component
	TeamComponent = CreateDefaultSubobject<UProximusTeamComponent>(TEXT("TeamComponent"));

	// Create Respawn Component
	RespawnComponent = CreateDefaultSubobject<UProximusRespawnComponent>(TEXT("RespawnComponent"));

	// Create Camera Boom
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 800.0f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 3.0f;

	// Create Follow Camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Character Movement
	GetCharacterMovement()->MaxWalkSpeed = 600.0f;
	GetCharacterMovement()->JumpZVelocity = 600.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

	// Default Team
	TeamId = 0;
}

void AProximusHeroBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProximusHeroBase, TeamId);
}

void AProximusHeroBase::BeginPlay()
{
	Super::BeginPlay();

	// Set Team
	if (TeamComponent)
	{
		TeamComponent->SetTeamId(TeamId);
	}

	// Bind Health Events
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &AProximusHeroBase::OnHealthChanged);
		HealthComponent->OnDeath.AddDynamic(this, &AProximusHeroBase::OnDeath);
		HealthComponent->OnRevive.AddDynamic(this, &AProximusHeroBase::OnRevive);
	}

	// Add Input Mapping Context
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void AProximusHeroBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Server GAS initialization
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		InitializeAbilitySystem();
	}
}

void AProximusHeroBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// Client GAS initialization
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

UAbilitySystemComponent* AProximusHeroBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

int32 AProximusHeroBase::GetTeamId() const
{
	return TeamComponent ? TeamComponent->GetTeamId() : -1;
}

void AProximusHeroBase::InitializeAbilitySystem()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	// Give default abilities
	GiveDefaultAbilities();

	// Apply default effects
	ApplyDefaultEffects();
}

void AProximusHeroBase::GiveDefaultAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return;
	}

	for (TSubclassOf<UProximusGameplayAbility>& AbilityClass : DefaultAbilities)
	{
		if (AbilityClass)
		{
			FGameplayAbilitySpec AbilitySpec(AbilityClass, 1, INDEX_NONE, this);
			AbilitySystemComponent->GiveAbility(AbilitySpec);
		}
	}
}

void AProximusHeroBase::ApplyDefaultEffects()
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return;
	}

	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	for (TSubclassOf<UGameplayEffect>& EffectClass : DefaultEffects)
	{
		if (EffectClass)
		{
			FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(EffectClass, 1.0f, EffectContext);
			if (SpecHandle.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
	}
}

void AProximusHeroBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Movement
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AProximusHeroBase::Move);
		}

		// Look
		if (LookAction)
		{
			EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AProximusHeroBase::Look);
		}

		// Jump
		if (JumpAction)
		{
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}

		// Abilities
		if (AbilityQAction)
		{
			EnhancedInput->BindAction(AbilityQAction, ETriggerEvent::Started, this, &AProximusHeroBase::ActivateAbilityQ);
		}

		if (AbilityEAction)
		{
			EnhancedInput->BindAction(AbilityEAction, ETriggerEvent::Started, this, &AProximusHeroBase::ActivateAbilityE);
		}

		if (AbilityRAction)
		{
			EnhancedInput->BindAction(AbilityRAction, ETriggerEvent::Started, this, &AProximusHeroBase::ActivateAbilityR);
		}

		if (AbilityRMBAction)
		{
			EnhancedInput->BindAction(AbilityRMBAction, ETriggerEvent::Started, this, &AProximusHeroBase::ActivateAbilityRMB);
		}
	}
}

void AProximusHeroBase::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller)
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AProximusHeroBase::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AProximusHeroBase::ActivateAbilityQ()
{
	if (AbilitySystemComponent)
	{
		FGameplayTagContainer TagContainer;
		TagContainer.AddTag(FGameplayTag::RequestGameplayTag(FName("Ability.Input.Q")));
		AbilitySystemComponent->TryActivateAbilitiesByTag(TagContainer);
	}
}

void AProximusHeroBase::ActivateAbilityE()
{
	if (AbilitySystemComponent)
	{
		FGameplayTagContainer TagContainer;
		TagContainer.AddTag(FGameplayTag::RequestGameplayTag(FName("Ability.Input.E")));
		AbilitySystemComponent->TryActivateAbilitiesByTag(TagContainer);
	}
}

void AProximusHeroBase::ActivateAbilityR()
{
	if (AbilitySystemComponent)
	{
		FGameplayTagContainer TagContainer;
		TagContainer.AddTag(FGameplayTag::RequestGameplayTag(FName("Ability.Input.R")));
		AbilitySystemComponent->TryActivateAbilitiesByTag(TagContainer);
	}
}

void AProximusHeroBase::ActivateAbilityRMB()
{
	if (AbilitySystemComponent)
	{
		FGameplayTagContainer TagContainer;
		TagContainer.AddTag(FGameplayTag::RequestGameplayTag(FName("Ability.Input.RMB")));
		AbilitySystemComponent->TryActivateAbilitiesByTag(TagContainer);
	}
}

void AProximusHeroBase::OnHealthChanged(float NewHealth, float MaxHealth, AActor* Instigator)
{
	// Update UI, play effects, etc.
}

void AProximusHeroBase::OnDeath(AActor* Killer)
{
	// Disable input
	DisableInput(Cast<APlayerController>(Controller));

	// Play death animation/effects
}

void AProximusHeroBase::OnRevive()
{
	// Enable input
	EnableInput(Cast<APlayerController>(Controller));

	// Play revive effects
}