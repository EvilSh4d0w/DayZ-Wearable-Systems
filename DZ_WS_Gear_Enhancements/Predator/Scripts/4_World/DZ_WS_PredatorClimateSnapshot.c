class DZ_WS_PredatorClimateSnapshot
{
	bool m_HasCompleteSet;
	bool m_HasBattery;
	float m_EnvironmentTemperature;
	float m_HeatComfort;
	float m_ClimatePower;
	float m_ClimateDemand;
	float m_LastClimateCorrection;
	float m_BatteryCharge;
	float m_BatteryCapacity;
	float m_EstimatedSeconds;

	static DZ_WS_PredatorClimateSnapshot Capture(PlayerBase player)
	{
		if (!GetGame().IsServer())
		{
			Error("[DZ_WS_Predator] Climate snapshot must be captured on the server");
			return null;
		}
		if (!player || !player.m_Environment)
		{
			Error("[DZ_WS_Predator] Climate snapshot requires a player and environment");
			return null;
		}

		DZ_WS_PredatorClimateSnapshot snapshot = new DZ_WS_PredatorClimateSnapshot;
		Environment environment = player.m_Environment;
		snapshot.m_HasCompleteSet = DZ_WS_PredatorProtection.HasCompleteSet(player);
		snapshot.m_EnvironmentTemperature = environment.GetTemperature();
		snapshot.m_HeatComfort = player.GetStatHeatComfort().Get();
		snapshot.m_ClimatePower = environment.DZ_WS_GetClimatePower();
		snapshot.m_ClimateDemand = environment.DZ_WS_GetClimateDemand();
		snapshot.m_LastClimateCorrection = environment.DZ_WS_GetLastClimateCorrection();

		ItemBase battery = DZ_WS_PredatorClimate.GetBattery(player);
		if (battery)
		{
			snapshot.m_HasBattery = true;
			snapshot.m_BatteryCharge = DZ_WS_PredatorClimate.GetCharge(battery);
			snapshot.m_BatteryCapacity = DZ_WS_PredatorClimate.GetMaxCharge(battery);
			float usage = DZ_WS_PredatorClimate.STANDBY_FRACTION + (1.0 - DZ_WS_PredatorClimate.STANDBY_FRACTION) * snapshot.m_ClimateDemand;
			float rate = DZ_WS_PredatorClimate.ENERGY_PER_SECOND * usage;
			if (player.DZ_WS_IsCloaked())
				rate += DZ_WS_PredatorClimate.CLOAK_ENERGY_PER_SECOND;
			if (rate > 0 && snapshot.m_ClimatePower > 0)
				snapshot.m_EstimatedSeconds = snapshot.m_BatteryCharge / rate;
		}

		return snapshot;
	}
}
