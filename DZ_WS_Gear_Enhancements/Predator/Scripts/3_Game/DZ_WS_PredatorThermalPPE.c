class DZ_WS_PredatorThermalPPE extends PPERequester_GameplayBase
{
	override protected void OnStart(Param par = null)
	{
		super.OnStart(par);
		SetTargetValueFloat(PostProcessEffectType.Glow, PPEGlow.PARAM_SATURATION, false, 0.0, 75, PPOperators.LOWEST);
		SetTargetValueFloat(PPEExceptions.EXPOSURE, PPEExposureNative.PARAM_INTENSITY, false, -1.0, 150, PPOperators.ADD);
	}
}

modded class PPERequesterRegistrations
{
	override protected void RegisterAdditionalRequesters()
	{
		super.RegisterAdditionalRequesters();
		PPERequesterBank.RegisterRequester(DZ_WS_PredatorThermalPPE);
	}
}
