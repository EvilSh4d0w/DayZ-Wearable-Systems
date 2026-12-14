class DZ_WS_PredatorCloak
{
	static const string RPC_NAMESPACE = "DZ_WS_PredatorCloak";

	void SetActive(CallType type, ParamsReadContext ctx, PlayerIdentity sender, Object target)
	{
		if (type != CallType.Server || !sender)
			return;

		Param1<bool> data;
		PlayerBase player = PlayerBase.Cast(target);
		if (!ctx.Read(data) || !player || !player.GetIdentity() || player.GetIdentity().GetId() != sender.GetId())
		{
			Error("[DZ_WS_Predator] Invalid cloak request");
			return;
		}
		player.DZ_WS_SetCloaked(data.param1);
	}
}

class DZ_WS_PredatorCloakVisuals
{
	static const float RANGE = 200;
	static const string MATERIAL_A = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorCloakA.rvmat";
	static const string MATERIAL_B = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorCloakB.rvmat";
	static const string TEXTURE = "#(argb,8,8,3)color(0.55,0.65,0.7,0.24,CA)";
	static const string BACKPACK_MATERIAL = "YRTSK_Predator_FREE\\data\\bp.rvmat";
	static const string BACKPACK_TEXTURE = "YRTSK_Predator_FREE\\data\\BP_co.paa";

	protected ref array<ref DZ_WS_PredatorVisualPart> m_Parts = new array<ref DZ_WS_PredatorVisualPart>;
	protected ref array<EntityAI> m_HiddenHeads = new array<EntityAI>;
	protected float m_ScanTimer;
	protected float m_FlickerTimer;
	protected bool m_Flicker;

	void Update(PlayerBase viewer, float delta)
	{
		if (!viewer)
		{
			Clear();
			return;
		}
		m_ScanTimer += delta;
		m_FlickerTimer += delta;
		if (m_FlickerTimer >= 0.8)
		{
			m_FlickerTimer = 0;
			m_Flicker = !m_Flicker;
		}
		if (m_ScanTimer < 0.3)
		{
			HideHeads();
			return;
		}
		m_ScanTimer = 0;

		array<Object> objects = new array<Object>;
		array<CargoBase> cargo = new array<CargoBase>;
		array<EntityAI> visuals = new array<EntityAI>;
		array<EntityAI> heads = new array<EntityAI>;
		GetGame().GetObjectsAtPosition3D(GetGame().GetCurrentCameraPosition(), RANGE, objects, cargo);
		CollectPlayer(viewer, visuals, heads);
		foreach (Object object: objects)
		{
			PlayerBase player = PlayerBase.Cast(object);
			if (player && player != viewer)
				CollectPlayer(player, visuals, heads);
		}

		for (int headIndex = m_HiddenHeads.Count() - 1; headIndex >= 0; headIndex--)
		{
			EntityAI previousHead = m_HiddenHeads[headIndex];
			if (!previousHead || previousHead.ToDelete() || heads.Find(previousHead) == -1)
			{
				if (previousHead && !previousHead.ToDelete())
					previousHead.SetInvisible(false);
				m_HiddenHeads.Remove(headIndex);
			}
		}
		foreach (EntityAI head: heads)
		{
			if (m_HiddenHeads.Find(head) == -1)
				m_HiddenHeads.Insert(head);
		}
		HideHeads();

		string material = MATERIAL_A;
		if (m_Flicker)
			material = MATERIAL_B;
		for (int i = m_Parts.Count() - 1; i >= 0; i--)
		{
			if (!m_Parts[i].m_Entity || visuals.Find(m_Parts[i].m_Entity) == -1)
			{
				m_Parts[i].Restore();
				m_Parts.Remove(i);
			}
		}
		foreach (EntityAI entity: visuals)
		{
			DZ_WS_PredatorVisualPart found;
			foreach (DZ_WS_PredatorVisualPart part: m_Parts)
			{
				if (part.m_Entity == entity)
				{
					found = part;
					break;
				}
			}
			if (found)
				found.SetMaterial(material);
			else if (entity.GetType() == "YRTSK_Predator_FREE_Backpack")
				m_Parts.Insert(new DZ_WS_PredatorVisualPart(entity, material, false, TEXTURE, true, "1_Backpack", BACKPACK_MATERIAL, BACKPACK_TEXTURE));
			else
				m_Parts.Insert(new DZ_WS_PredatorVisualPart(entity, material, false, TEXTURE, true));
		}
	}

	protected void CollectPlayer(PlayerBase player, array<EntityAI> visuals, array<EntityAI> heads)
	{
		if (player.m_CharactersHead && !player.m_CharactersHead.ToDelete() && DZ_WS_PredatorProtection.HasCompleteSet(player))
			heads.Insert(player.m_CharactersHead);
		if (!player.DZ_WS_IsCloaked())
			return;
		CollectParts(player, visuals);
		CollectParts(player.m_CharactersHead, visuals);
		CollectParts(player.GetEntityInHands(), visuals);
	}

	protected void CollectParts(EntityAI entity, array<EntityAI> visuals)
	{
		if (!entity || entity.ToDelete() || visuals.Find(entity) != -1)
			return;
		visuals.Insert(entity);
		GameInventory inventory = entity.GetInventory();
		if (!inventory)
			return;
		for (int i = 0; i < inventory.AttachmentCount(); i++)
			CollectParts(inventory.GetAttachmentFromIndex(i), visuals);
	}

	protected void HideHeads()
	{
		foreach (EntityAI head: m_HiddenHeads)
		{
			if (head && !head.ToDelete())
				head.SetInvisible(true);
		}
	}

	void Clear()
	{
		foreach (DZ_WS_PredatorVisualPart part: m_Parts)
			part.Restore();
		m_Parts.Clear();
		foreach (EntityAI head: m_HiddenHeads)
		{
			if (head && !head.ToDelete())
				head.SetInvisible(false);
		}
		m_HiddenHeads.Clear();
		m_ScanTimer = 0;
	}
}
