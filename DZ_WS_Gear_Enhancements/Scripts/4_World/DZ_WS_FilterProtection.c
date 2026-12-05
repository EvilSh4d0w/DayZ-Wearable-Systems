class DZ_WS_FilterProtection
{
	static const float FILTER_PER_SECOND = 0.3;

	static bool IsSetPart(PlayerBase player, string slot, string type)
	{
		ItemBase part = ItemBase.Cast(player.GetInventory().FindAttachmentByName(slot));
		return part && part.IsKindOf(type) && !part.IsRuined();
	}

	static GasMask_Filter GetFilter(EntityAI holder, string slot)
	{
		if (!holder)
			return null;

		GasMask_Filter filter = GasMask_Filter.Cast(holder.GetInventory().FindAttachmentByName(slot));
		if (!filter || filter.IsRuined() || filter.GetQuantity() <= 0)
			return null;

		return filter;
	}

	static void ConsumeFilter(GasMask_Filter filter, float deltaT)
	{
		if (!filter)
			return;

		float amount = Math.Min(FILTER_PER_SECOND * deltaT, filter.GetQuantity());
		float ratio = filter.GetFilterDamageRatio();
		if (ratio > 0)
			amount = Math.Min(amount, filter.GetHealth("", "") / ratio);

		filter.AddQuantity(-amount);
		filter.AddHealth("", "", -amount * ratio);
	}
}
