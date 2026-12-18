class DZ_WS_PredatorClimate
{
	static const float ENERGY_PER_SECOND = 0.027777778;
	static const float STANDBY_FRACTION = 0.01;
	static const float CLOAK_ENERGY_PER_SECOND = 0.138888889;

	static ItemBase GetBattery(PlayerBase player)
	{
		if (!DZ_WS_PredatorProtection.HasCompleteSet(player))
			return null;

		EntityAI backpack = player.GetInventory().FindAttachmentByName("Back");
		if (!backpack || !backpack.GetInventory())
			return null;

		ItemBase battery = ItemBase.Cast(backpack.GetInventory().FindAttachmentByName("DZ_WS_Predator_ClimateBattery"));
		if (!battery || battery.IsRuined())
			return null;

		string type = battery.GetType();
		if (type != "Battery9V" && type != "CarBattery" && type != "KCG_T_Battery9V" && type != "KCG_T_Battery9V_Super" && type != "YRTSK_ItemPack_Battery" && type != "YRTSK_Jetpack_Battery")
			return null;

		return battery;
	}

	static float GetCharge(ItemBase battery)
	{
		if (battery.GetType() == "YRTSK_Jetpack_Battery")
			return battery.GetQuantity();

		ComponentEnergyManager energy = battery.GetCompEM();
		if (!energy)
		{
			Error("[DZ_WS_Predator] Climate battery has no energy manager: " + battery.GetType());
			return 0;
		}
		return energy.GetEnergy();
	}

	static float GetMaxCharge(ItemBase battery)
	{
		if (battery.GetType() == "YRTSK_Jetpack_Battery")
			return battery.GetQuantityMax();

		ComponentEnergyManager energy = battery.GetCompEM();
		if (!energy)
		{
			Error("[DZ_WS_Predator] Climate battery has no energy manager: " + battery.GetType());
			return 0;
		}
		return energy.GetEnergyMax();
	}

	static bool ConsumeCharge(ItemBase battery, float amount)
	{
		if (battery.GetType() == "YRTSK_Jetpack_Battery")
		{
			float before = battery.GetQuantity();
			battery.AddQuantity(-amount, false, false);
			if (battery.GetQuantity() >= before)
			{
				Error("[DZ_WS_Predator] Failed to consume jetpack battery charge");
				return false;
			}
			return true;
		}

		ComponentEnergyManager energy = battery.GetCompEM();
		if (!energy || !energy.ConsumeEnergy(amount))
		{
			Error("[DZ_WS_Predator] Failed to consume climate battery energy");
			return false;
		}
		battery.SetSynchDirty();
		return true;
	}
}

modded class Environment
{
	protected float m_DZ_WS_ClimatePower;
	protected float m_DZ_WS_ClimateDemand;
	protected float m_DZ_WS_LastClimateCorrection;

	void DZ_WS_SetClimatePower(float power)
	{
		m_DZ_WS_ClimatePower = Math.Clamp(power, 0.0, 1.0);
	}

	float DZ_WS_GetClimateDemand()
	{
		if (m_HeatComfortBehaviorCategory == EEnvironmentHeatcomfortBehaviorCategory.CAR_ENGINE_ON)
			return 0;
		return m_DZ_WS_ClimateDemand;
	}

	float DZ_WS_GetClimatePower()
	{
		return m_DZ_WS_ClimatePower;
	}

	float DZ_WS_GetLastClimateCorrection()
	{
		return m_DZ_WS_LastClimateCorrection;
	}

	override protected float EnvTempToCoef(float pTemp)
	{
		float coefficient = super.EnvTempToCoef(pTemp);
		if (!m_EnvironmentSnapshot)
			return coefficient;

		// The snapshot is from the preceding environment update and includes its correction.
		float unregulated = m_EnvironmentSnapshot.m_TargetHeatComfort - m_DZ_WS_LastClimateCorrection;
		m_DZ_WS_ClimateDemand = Math.Clamp(Math.AbsFloat(unregulated), 0.0, 1.0);
		m_DZ_WS_LastClimateCorrection = -Math.Clamp(unregulated, -1.0, 1.0) * m_DZ_WS_ClimatePower;
		return coefficient + m_DZ_WS_LastClimateCorrection;
	}
}

modded class PlayerBase
{
	protected ItemBase m_DZ_WS_ClimateEnergyBattery;
	protected float m_DZ_WS_ClimateEnergyCarry;
	protected bool m_DZ_WS_Cloaked;

	void PlayerBase()
	{
		RegisterNetSyncVariableBool("m_DZ_WS_Cloaked");
	}

	bool DZ_WS_IsCloaked()
	{
		return m_DZ_WS_Cloaked;
	}

	bool DZ_WS_HasFirearmInHands()
	{
		EntityAI hands = GetEntityInHands();
		return hands && hands.IsWeapon();
	}

	void DZ_WS_SetCloaked(bool active)
	{
		if (!GetGame().IsServer())
			return;

		if (active)
		{
			ItemBase battery = DZ_WS_PredatorClimate.GetBattery(this);
			if (DZ_WS_PredatorCloak.DEACTIVATE_WHILE_HOLDING_FIREARM && DZ_WS_HasFirearmInHands())
			{
				Print("[DZ_WS_Predator] Cloak activation refused: firearm in hands");
				active = false;
			}
			else if (!IsAlive() || !IsPlayerSelected() || IsUnconscious() || !battery || DZ_WS_PredatorClimate.GetCharge(battery) <= 0)
				active = false;
		}
		if (m_DZ_WS_Cloaked != active)
		{
			m_DZ_WS_Cloaked = active;
			SetSynchDirty();
		}
	}

	override void OnItemInHandsChanged()
	{
		super.OnItemInHandsChanged();
		if (GetGame().IsServer() && DZ_WS_PredatorCloak.DEACTIVATE_WHILE_HOLDING_FIREARM && DZ_WS_IsCloaked() && DZ_WS_HasFirearmInHands())
			DZ_WS_SetCloaked(false);
	}

	override void OnScheduledTick(float deltaTime)
	{
		if (g_Game.IsServer() && DZ_WS_PredatorCloak.DEACTIVATE_WHILE_HOLDING_FIREARM && DZ_WS_IsCloaked() && DZ_WS_HasFirearmInHands())
			DZ_WS_SetCloaked(false);
		if (g_Game.IsServer() && m_Environment)
		{
			m_Environment.DZ_WS_SetClimatePower(0);
			ItemBase battery;
			if (IsAlive() && IsPlayerSelected())
			{
				battery = DZ_WS_PredatorClimate.GetBattery(this);
			}
			if (m_DZ_WS_ClimateEnergyBattery != battery)
			{
				m_DZ_WS_ClimateEnergyBattery = battery;
				m_DZ_WS_ClimateEnergyCarry = 0;
			}
			if (DZ_WS_IsCloaked() && (!battery || !IsAlive() || !IsPlayerSelected() || IsUnconscious()))
				DZ_WS_SetCloaked(false);
			if (battery && deltaTime > 0)
			{
				float charge = DZ_WS_PredatorClimate.GetCharge(battery);
				if (charge > 0)
				{
					float demand = m_Environment.DZ_WS_GetClimateDemand();
					float usage = DZ_WS_PredatorClimate.STANDBY_FRACTION + (1.0 - DZ_WS_PredatorClimate.STANDBY_FRACTION) * demand;
					float requested = DZ_WS_PredatorClimate.ENERGY_PER_SECOND * usage * deltaTime;
					float cloakRequested = 0;
					if (DZ_WS_IsCloaked())
						cloakRequested = DZ_WS_PredatorClimate.CLOAK_ENERGY_PER_SECOND * deltaTime;
					if (cloakRequested > 0 && charge - Math.Max(0, m_DZ_WS_ClimateEnergyCarry) < requested + cloakRequested)
					{
						DZ_WS_SetCloaked(false);
						cloakRequested = 0;
					}
					float totalRequested = requested + cloakRequested;
					if (battery.GetType() == "YRTSK_Jetpack_Battery")
					{
						float available = Math.Max(0, charge - m_DZ_WS_ClimateEnergyCarry);
						float supplied = Math.Min(available, totalRequested);
						float total = supplied + m_DZ_WS_ClimateEnergyCarry;
						float amount = Math.Min(charge, Math.Max(0, total));
						// Keep sub-precision debits until the quantity can represent them.
						if (amount <= 0 || charge - amount == charge)
						{
							m_DZ_WS_ClimateEnergyCarry = total;
							m_Environment.DZ_WS_SetClimatePower(supplied / totalRequested);
						}
						else if (DZ_WS_PredatorClimate.ConsumeCharge(battery, amount))
						{
							m_DZ_WS_ClimateEnergyCarry = total - (charge - DZ_WS_PredatorClimate.GetCharge(battery));
							m_Environment.DZ_WS_SetClimatePower(supplied / totalRequested);
						}
						else
							DZ_WS_SetCloaked(false);
					}
					else
					{
						float energyAmount = Math.Min(charge, totalRequested);
						if (energyAmount > 0 && DZ_WS_PredatorClimate.ConsumeCharge(battery, energyAmount))
							m_Environment.DZ_WS_SetClimatePower(energyAmount / totalRequested);
						else
							DZ_WS_SetCloaked(false);
					}
					if (DZ_WS_PredatorClimate.GetCharge(battery) <= 0)
						DZ_WS_SetCloaked(false);
				}
				else
					DZ_WS_SetCloaked(false);
			}
		}

		super.OnScheduledTick(deltaTime);
	}
}
