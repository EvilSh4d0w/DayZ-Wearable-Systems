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

class DZ_WS_PredatorCloakHeatHaze extends PointLightBase
{
	void DZ_WS_PredatorCloakHeatHaze()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(1);
		SetBrightnessTo(1);
		SetDiffuseColor(0, 0, 0);
		SetAmbientColor(0, 0, 0);
		SetCastShadow(false);
		SetFlareVisible(false);
		EnableHeatHaze(true);
		SetHeatHazeRadius(0.23);
		SetHeatHazePower(0.010);
	}
}

class DZ_WS_PredatorCloakHazeTarget
{
	PlayerBase m_Player;
	DZ_WS_PredatorCloakHeatHaze m_Light;

	void DZ_WS_PredatorCloakHazeTarget(PlayerBase player)
	{
		m_Player = player;
		m_Light = DZ_WS_PredatorCloakHeatHaze.Cast(ScriptedLightBase.CreateLight(DZ_WS_PredatorCloakHeatHaze, player.GetPosition()));
		if (!m_Light)
			return;

		int bone = player.GetBoneIndexByName("spine3");
		if (bone >= 0)
			m_Light.AttachOnObjectPivot(player, bone);
		else
			m_Light.AttachOnObject(player, "0 1 0");
	}

	void Update(float power)
	{
		if (m_Light && !m_Light.ToDelete())
			m_Light.SetHeatHazePower(power);
	}

	void Clear()
	{
		if (m_Light && !m_Light.ToDelete())
			m_Light.Destroy();
		m_Light = null;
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
	protected ref array<ref DZ_WS_PredatorCloakHazeTarget> m_HazeTargets = new array<ref DZ_WS_PredatorCloakHazeTarget>;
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
		array<PlayerBase> cloakedPlayers = new array<PlayerBase>;
		GetGame().GetObjectsAtPosition3D(GetGame().GetCurrentCameraPosition(), RANGE, objects, cargo);
		CollectPlayer(viewer, visuals, heads, cloakedPlayers);
		foreach (Object object: objects)
		{
			PlayerBase player = PlayerBase.Cast(object);
			if (player && player != viewer)
				CollectPlayer(player, visuals, heads, cloakedPlayers);
		}

		UpdateHaze(cloakedPlayers);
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
			{
				found.SetMaterial(material);
				found.RefreshCloak();
			}
			else if (entity.GetType() == "YRTSK_Predator_FREE_Backpack")
				m_Parts.Insert(new DZ_WS_PredatorVisualPart(entity, material, false, TEXTURE, true, "1_Backpack", BACKPACK_MATERIAL, BACKPACK_TEXTURE));
			else
				m_Parts.Insert(new DZ_WS_PredatorVisualPart(entity, material, false, TEXTURE, true));
		}
	}

	protected void CollectPlayer(PlayerBase player, array<EntityAI> visuals, array<EntityAI> heads, array<PlayerBase> cloakedPlayers)
	{
		if (player.m_CharactersHead && !player.m_CharactersHead.ToDelete() && DZ_WS_PredatorProtection.HasCompleteSet(player))
			heads.Insert(player.m_CharactersHead);
		if (!player.DZ_WS_IsCloaked())
			return;
		cloakedPlayers.Insert(player);
		CollectParts(player, visuals);
		CollectParts(player.m_CharactersHead, visuals);
		CollectParts(player.GetEntityInHands(), visuals);
	}

	protected void UpdateHaze(array<PlayerBase> players)
	{
		for (int i = m_HazeTargets.Count() - 1; i >= 0; i--)
		{
			DZ_WS_PredatorCloakHazeTarget previous = m_HazeTargets[i];
			if (!previous.m_Player || previous.m_Player.ToDelete() || players.Find(previous.m_Player) == -1)
			{
				previous.Clear();
				m_HazeTargets.Remove(i);
			}
		}

		float power = 0.010 + 0.002 * Math.Sin(GetGame().GetTime() * 0.001);
		foreach (PlayerBase player: players)
		{
			DZ_WS_PredatorCloakHazeTarget found = null;
			foreach (DZ_WS_PredatorCloakHazeTarget haze: m_HazeTargets)
			{
				if (haze.m_Player == player)
				{
					found = haze;
					break;
				}
			}
			if (!found)
			{
				found = new DZ_WS_PredatorCloakHazeTarget(player);
				m_HazeTargets.Insert(found);
			}
			found.Update(power);
		}
	}

	protected void CollectParts(EntityAI entity, array<EntityAI> visuals)
	{
		if (!entity || entity.ToDelete() || visuals.Find(entity) != -1)
			return;
		visuals.Insert(entity);
		Weapon_Base weapon = Weapon_Base.Cast(entity);
		if (weapon)
		{
			for (int muzzle = 0; muzzle < weapon.GetMuzzleCount(); muzzle++)
				CollectParts(weapon.GetMagazine(muzzle), visuals);
		}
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
		foreach (DZ_WS_PredatorCloakHazeTarget haze: m_HazeTargets)
			haze.Clear();
		m_HazeTargets.Clear();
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
