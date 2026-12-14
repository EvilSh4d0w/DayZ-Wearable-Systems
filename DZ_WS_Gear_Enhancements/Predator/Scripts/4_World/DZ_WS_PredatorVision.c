class DZ_WS_PredatorVision
{
	static const string RPC_NAMESPACE = "DZ_WS_PredatorVision";
	static const float ENERGY_PER_SECOND = 0.013888889;
	static const float HUD_ENERGY_PER_SECOND = 0.00013888889;

	static float GetEnergyRate(int mode)
	{
		if (mode == DZ_WS_PredatorVisionMode.OFF)
			return HUD_ENERGY_PER_SECOND;
		return ENERGY_PER_SECOND;
	}

	static ItemBase GetHelmetBattery(PlayerBase player)
	{
		if (!player || !player.GetInventory())
			return null;

		EntityAI helmet = player.GetInventory().FindAttachmentByName("Headgear");
		if (!helmet || helmet.GetType() != "YRTSK_Predator_FREE_Helmet" || helmet.IsRuined() || !helmet.GetInventory())
			return null;

		ItemBase battery = ItemBase.Cast(helmet.GetInventory().FindAttachmentByName("BatteryD"));
		if (!battery || battery.IsRuined())
			return null;
		string type = battery.GetType();
		if (type != "Battery9V" && type != "KCG_T_Battery9V" && type != "KCG_T_Battery9V_Super")
			return null;

		if (!battery.GetCompEM())
		{
			Error("[DZ_WS_Predator] Helmet battery has no energy manager");
			return null;
		}
		return battery;
	}

	void SetMode(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server || !sender)
			return;

		Param1<int> data;
		PlayerBase player = PlayerBase.Cast(target);
		if (!ctx.Read(data) || !player || !player.GetIdentity() || player.GetIdentity().GetId() != sender.GetId())
		{
			Error("[DZ_WS_Predator] Invalid vision request");
			return;
		}
		if (data.param1 != DZ_WS_PredatorVisionMode.OFF && data.param1 != DZ_WS_PredatorVisionMode.NIGHT)
		{
			Error("[DZ_WS_Predator] Invalid vision mode");
			return;
		}
		player.DZ_WS_SetVisionMode(data.param1);
	}
}

modded class PlayerBase
{
	protected int m_DZ_WS_VisionMode;
	protected bool m_DZ_WS_HudPowered;
	protected float m_DZ_WS_VisionTelemetryTimer;
	protected bool m_DZ_WS_IntegratedNightVision;
	protected ItemBase m_DZ_WS_HudEnergyBattery;
	protected float m_DZ_WS_HudEnergyCarry;

	void PlayerBase()
	{
		RegisterNetSyncVariableInt("m_DZ_WS_VisionMode", DZ_WS_PredatorVisionMode.OFF, DZ_WS_PredatorVisionMode.COUNT - 1);
		RegisterNetSyncVariableBool("m_DZ_WS_HudPowered");
	}

	int DZ_WS_GetVisionMode()
	{
		return m_DZ_WS_VisionMode;
	}

	bool DZ_WS_IsHudPowered()
	{
		return m_DZ_WS_HudPowered;
	}

	protected void DZ_WS_SetHudPowered(bool powered)
	{
		if (m_DZ_WS_HudPowered != powered)
		{
			m_DZ_WS_HudPowered = powered;
			m_DZ_WS_VisionTelemetryTimer = 2.0;
			SetSynchDirty();
		}
	}

	void DZ_WS_SetIntegratedNightVision(bool active)
	{
		m_DZ_WS_IntegratedNightVision = active;
		DZ_WS_PredatorNightVisionState.SetActive(active && !DZ_WS_HasExternalNightVision());
	}

	bool DZ_WS_HasExternalNightVision()
	{
		return super.IsNVGWorking();
	}

	override bool IsNVGWorking()
	{
		return m_DZ_WS_IntegratedNightVision || super.IsNVGWorking();
	}

	override int GetNVType()
	{
		if (!super.IsNVGWorking() && m_DZ_WS_IntegratedNightVision)
			return NVTypes.NV_GOGGLES;
		return super.GetNVType();
	}

	void DZ_WS_SetVisionMode(int mode)
	{
		if (!g_Game.IsServer())
			return;

		if (mode != DZ_WS_PredatorVisionMode.OFF && mode != DZ_WS_PredatorVisionMode.NIGHT)
		{
			Error("[DZ_WS_Predator] Unavailable vision mode requested");
			return;
		}

		if (mode != DZ_WS_PredatorVisionMode.OFF)
		{
			ItemBase battery = DZ_WS_PredatorVision.GetHelmetBattery(this);
			if (!IsAlive() || !IsPlayerSelected() || IsUnconscious() || !DZ_WS_PredatorProtection.HasCompleteSet(this) || !battery || battery.GetCompEM().GetEnergy() <= 0)
				mode = DZ_WS_PredatorVisionMode.OFF;
		}

		if (m_DZ_WS_VisionMode != mode)
		{
			m_DZ_WS_VisionMode = mode;
			m_DZ_WS_VisionTelemetryTimer = 2.0;
			SetSynchDirty();
		}
	}

	override void OnScheduledTick(float deltaTime)
	{
		super.OnScheduledTick(deltaTime);

		if (!g_Game.IsServer())
			return;

		ItemBase battery = DZ_WS_PredatorVision.GetHelmetBattery(this);
		if (!IsAlive() || !IsPlayerSelected() || IsUnconscious() || !battery)
		{
			m_DZ_WS_HudEnergyBattery = null;
			m_DZ_WS_HudEnergyCarry = 0;
			DZ_WS_SetVisionMode(DZ_WS_PredatorVisionMode.OFF);
			DZ_WS_SetHudPowered(false);
			return;
		}
		if (m_DZ_WS_HudEnergyBattery != battery)
		{
			m_DZ_WS_HudEnergyBattery = battery;
			m_DZ_WS_HudEnergyCarry = 0;
		}
		if (m_DZ_WS_VisionMode != DZ_WS_PredatorVisionMode.OFF && !DZ_WS_PredatorProtection.HasCompleteSet(this))
			DZ_WS_SetVisionMode(DZ_WS_PredatorVisionMode.OFF);
		if (deltaTime <= 0)
			return;

		ComponentEnergyManager energy = battery.GetCompEM();
		float charge = energy.GetEnergy();
		float requested = DZ_WS_PredatorVision.GetEnergyRate(m_DZ_WS_VisionMode) * deltaTime + m_DZ_WS_HudEnergyCarry;
		float amount = Math.Min(charge, requested);
		if (charge <= 0)
		{
			DZ_WS_SetVisionMode(DZ_WS_PredatorVisionMode.OFF);
			DZ_WS_SetHudPowered(false);
			return;
		}
		if (amount > 0)
		{
			if (!energy.ConsumeEnergy(amount))
			{
				Error("[DZ_WS_Predator] Failed to consume helmet battery energy");
				DZ_WS_SetVisionMode(DZ_WS_PredatorVisionMode.OFF);
				DZ_WS_SetHudPowered(false);
				return;
			}
			float consumed = charge - energy.GetEnergy();
			// Carry floating-point rounding error forward, especially for large batteries.
			m_DZ_WS_HudEnergyCarry = requested - consumed;
			if (consumed > 0)
				battery.SetSynchDirty();
		}
		else
		{
			m_DZ_WS_HudEnergyCarry = requested;
		}
		if (charge <= requested)
		{
			DZ_WS_SetVisionMode(DZ_WS_PredatorVisionMode.OFF);
			DZ_WS_SetHudPowered(false);
			return;
		}

		DZ_WS_SetHudPowered(true);
		m_DZ_WS_VisionTelemetryTimer += deltaTime;
		if (m_DZ_WS_VisionTelemetryTimer >= 2.0)
		{
			m_DZ_WS_VisionTelemetryTimer = 0;
			DZ_WS_SendVisionTelemetry(battery);
			if (m_DZ_WS_VisionMode == DZ_WS_PredatorVisionMode.TRAIL)
				DZ_WS_PredatorTrailStore.SendNearby(this);
		}
	}

	protected void DZ_WS_SendVisionTelemetry(ItemBase helmetBattery)
	{
		if (!GetIdentity() || !helmetBattery || !helmetBattery.GetCompEM())
			return;

		DZ_WS_PredatorClimateSnapshot climate = DZ_WS_PredatorClimateSnapshot.Capture(this);
		if (!climate)
			return;

		float packFraction = -1;
		float packSeconds = -1;
		if (climate.m_HasBattery && climate.m_BatteryCapacity > 0)
		{
			packFraction = Math.Clamp(climate.m_BatteryCharge / climate.m_BatteryCapacity, 0, 1);
			if (climate.m_ClimatePower > 0)
				packSeconds = climate.m_EstimatedSeconds;
		}

		ComponentEnergyManager helmetEnergy = helmetBattery.GetCompEM();
		float helmetFraction = -1;
		if (helmetEnergy.GetEnergyMax() > 0)
			helmetFraction = Math.Clamp(helmetEnergy.GetEnergy() / helmetEnergy.GetEnergyMax(), 0, 1);
		float helmetSeconds = helmetEnergy.GetEnergy() / DZ_WS_PredatorVision.GetEnergyRate(m_DZ_WS_VisionMode);

		GetRPCManager().SendRPC(DZ_WS_PredatorVision.RPC_NAMESPACE, "Telemetry", new Param9<float, float, float, float, float, float, float, float, float>(climate.m_EnvironmentTemperature, climate.m_HeatComfort, climate.m_ClimatePower, climate.m_ClimateDemand, climate.m_LastClimateCorrection, packFraction, packSeconds, helmetFraction, helmetSeconds), true, GetIdentity(), this);
	}

	override void EEKilled(Object killer)
	{
		if (g_Game.IsServer())
		{
			DZ_WS_SetVisionMode(DZ_WS_PredatorVisionMode.OFF);
			DZ_WS_SetHudPowered(false);
			DZ_WS_SetCloaked(false);
		}
		super.EEKilled(killer);
	}

	override void OnDisconnect()
	{
		if (g_Game.IsServer())
		{
			DZ_WS_SetVisionMode(DZ_WS_PredatorVisionMode.OFF);
			DZ_WS_SetHudPowered(false);
			DZ_WS_SetCloaked(false);
		}
		super.OnDisconnect();
	}
}
