class DZ_WS_PredatorProtection
{
	static const float ABC_FILTER_PER_SECOND = 0.3;
	static const float BIO_FILTER_PER_EXPOSURE = 1.0;

	static bool IsSetPart(PlayerBase player, string slot, string type)
	{
		ItemBase part = ItemBase.Cast(player.GetInventory().FindAttachmentByName(slot));
		return part && part.GetType() == type && !part.IsRuined();
	}

	static bool HasCompleteSet(PlayerBase player)
	{
		if (!player)
			return false;

		if (!IsSetPart(player, "Headgear", "YRTSK_Predator_FREE_Helmet"))
			return false;
		if (!IsSetPart(player, "Body", "YRTSK_Predator_FREE_Torso"))
			return false;
		if (!IsSetPart(player, "Legs", "YRTSK_Predator_FREE_Pants"))
			return false;
		if (!IsSetPart(player, "Gloves", "YRTSK_Predator_FREE_Gloves"))
			return false;
		if (!IsSetPart(player, "Feet", "YRTSK_Predator_FREE_Boots"))
			return false;
		return IsSetPart(player, "Back", "YRTSK_Predator_FREE_Backpack");
	}

	static ItemBase GetFilter(PlayerBase player, string slot)
	{
		if (!HasCompleteSet(player))
			return null;

		EntityAI backpack = player.GetInventory().FindAttachmentByName("Back");
		ItemBase filter = ItemBase.Cast(backpack.GetInventory().FindAttachmentByName(slot));
		if (!filter || filter.IsRuined() || filter.GetQuantity() <= 0)
			return null;

		if (!GasMask_Filter.Cast(filter))
		{
			if (slot == "DZ_WS_Predator_BIO" || filter.GetType() != "YRTSK_ItemPack_GasFilter")
				return null;
		}

		return filter;
	}

	static ItemBase GetABCFilter(PlayerBase player)
	{
		ItemBase filter = GetFilter(player, "DZ_WS_Predator_ABC1");
		if (filter)
			return filter;

		return GetFilter(player, "DZ_WS_Predator_ABC2");
	}

	static float ConsumeFilter(ItemBase filter, float requested)
	{
		float amount = Math.Min(requested, filter.GetQuantity());
		float ratio = filter.GetFilterDamageRatio();
		if (ratio > 0)
			amount = Math.Min(amount, filter.GetHealth("", "") / ratio);

		filter.AddQuantity(-amount);
		filter.AddHealth("", "", -amount * ratio);
		return amount;
	}

	static void ConsumeABC(PlayerBase player, float amount)
	{
		ItemBase filter = GetABCFilter(player);
		if (!filter)
			return;

		amount -= ConsumeFilter(filter, amount);
		if (amount > 0)
		{
			filter = GetABCFilter(player);
			if (filter)
				ConsumeFilter(filter, amount);
		}
	}
}

modded class AreaExposureMdfr
{
	override void OnTick(PlayerBase player, float deltaT)
	{
		super.OnTick(player, deltaT);
		DZ_WS_PredatorProtection.ConsumeABC(player, DZ_WS_PredatorProtection.ABC_FILTER_PER_SECOND * deltaT);
	}

	override void BleedingSourceCreateCheck(PlayerBase player)
	{
		if (DZ_WS_PredatorProtection.GetABCFilter(player))
			return;

		super.BleedingSourceCreateCheck(player);
	}
}

modded class PluginTransmissionAgents
{
	override float TransmitAgentsEx(EntityAI source, EntityAI target, int pathway, int dose_size = 1000, int agents = 0)
	{
		PlayerBase player = PlayerBase.Cast(target);
		if (g_Game.IsServer() && player)
		{
			if (pathway == AGT_AIRBOURNE_CHEMICAL && DZ_WS_PredatorProtection.GetABCFilter(player))
				return 0;

			if (pathway == AGT_AIRBOURNE_BIOLOGICAL)
			{
				ItemBase filter = DZ_WS_PredatorProtection.GetFilter(player, "DZ_WS_Predator_BIO");
				if (filter)
				{
					int sourceAgents = agents;
					if (!sourceAgents && source)
						sourceAgents = source.GetAgents();

					int biologicalAgents = DZ_WS_PredatorBiologicalAgents(source, sourceAgents);
					if (biologicalAgents)
					{
						DZ_WS_PredatorProtection.ConsumeFilter(filter, DZ_WS_PredatorProtection.BIO_FILTER_PER_EXPOSURE);
						int remainingAgents = sourceAgents & ~biologicalAgents;
						if (remainingAgents)
							return super.TransmitAgentsEx(source, target, pathway, dose_size, remainingAgents);
						return 0;
					}
				}
			}
		}

		return super.TransmitAgentsEx(source, target, pathway, dose_size, agents);
	}

	protected int DZ_WS_PredatorBiologicalAgents(EntityAI source, int agents)
	{
		Man sourcePlayer = Man.Cast(source);
		if (!sourcePlayer)
			return 0;

		float sourceProtection = GetProtectionLevelCachedEquipment(DEF_BIOLOGICAL, ECachedEquipmentItemCategory.EYEWEAR | ECachedEquipmentItemCategory.MASK, sourcePlayer);
		if (sourceProtection >= 1)
			return 0;

		int biologicalAgents = 0;
		int count = Math.GetNumberOfSetBits(agents);
		for (int i = 0; i < count; i++)
		{
			int agent = Math.Pow(2, Math.GetNthBitSet(agents, i));
			if (agent != eAgents.CHEMICAL_POISON && GetAgentTransferabilityAirOut(agent) > 0)
				biologicalAgents = biologicalAgents | agent;
		}
		return biologicalAgents;
	}
}
