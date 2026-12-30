class DZ_WS_PredatorCloak
{
	static const string RPC_NAMESPACE = "DZ_WS_PredatorCloak";
	static const bool DEACTIVATE_WHILE_HOLDING_FIREARM = false;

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

modded class Weapon_Base
{
	override void OnFire(int muzzle_index)
	{
		super.OnFire(muzzle_index);
		if (!GetGame().IsServer())
			return;

		PlayerBase player = PlayerBase.Cast(GetHierarchyRootPlayer());
		if (player && player.GetEntityInHands() == this && player.DZ_WS_IsCloaked())
			player.DZ_WS_SetCloaked(false);
	}
}

modded class PlayerBase
{
#ifndef SERVER
	protected DZ_WS_PredatorCloakHiddenHands m_DZ_WS_FrameHiddenHands;

	void DZ_WS_SetFrameHiddenHands(DZ_WS_PredatorCloakHiddenHands hands)
	{
		m_DZ_WS_FrameHiddenHands = hands;
		if (hands)
			SetEventMask(EntityEvent.POSTFRAME);
	}

	override void EOnPostFrame(IEntity other, int extra)
	{
		super.EOnPostFrame(other, extra);
		if (m_DZ_WS_FrameHiddenHands)
			m_DZ_WS_FrameHiddenHands.RefreshFrame();
	}
#endif
}

class DZ_WS_PredatorCloakHeatHaze extends PointLightBase
{
	static const bool EXPERIMENTAL_VISIBLE_LIGHT_DIAGNOSTIC = false;

	void DZ_WS_PredatorCloakHeatHaze()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(1);
		SetBrightnessTo(1);
		SetDiffuseColor(0, 0, 0);
		SetAmbientColor(0, 0, 0);
		if (EXPERIMENTAL_VISIBLE_LIGHT_DIAGNOSTIC)
		{
			SetRadiusTo(3);
			SetDiffuseColor(1, 0, 1);
			SetAmbientColor(1, 0, 1);
		}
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
		{
			Error("[DZ_WS_Predator] Could not create cloak heat haze light");
			return;
		}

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

class DZ_WS_PredatorCloakHiddenHands
{
	static const bool EXPERIMENTAL_HAND_POSTFRAME = true;
	PlayerBase m_Player;
	protected bool m_Owned;
	protected bool m_DZ_WS_HasReportedHandState;
	protected bool m_DZ_WS_LastAccessorHidden;
	protected bool m_DZ_WS_LastWeaponVisible;
	protected string m_DZ_WS_LastWeaponType;
	protected EntityAI m_Weapon;
	protected ref array<ref DZ_WS_PredatorVisualPart> m_WeaponParts = new array<ref DZ_WS_PredatorVisualPart>;
	protected bool m_ReportedFrame;

	void DZ_WS_PredatorCloakHiddenHands(PlayerBase player)
	{
		m_Player = player;
#ifndef SERVER
		if (EXPERIMENTAL_HAND_POSTFRAME)
			player.DZ_WS_SetFrameHiddenHands(this);
#endif
	}

	void SetWeaponParts(EntityAI weapon, array<EntityAI> entities, array<ref DZ_WS_PredatorVisualPart> trackedParts)
	{
		m_Weapon = weapon;
		m_WeaponParts.Clear();
		foreach (DZ_WS_PredatorVisualPart part: trackedParts)
		{
			if (part.m_Entity && entities.Find(part.m_Entity) != -1)
				m_WeaponParts.Insert(part);
		}
	}

	void RefreshFrame()
	{
		if (!m_Player || m_Player.ToDelete() || !m_Player.DZ_WS_IsCloaked() || !m_Weapon || m_Weapon.ToDelete() || m_Player.GetEntityInHands() != m_Weapon)
			return;

		HumanItemAccessor accessor = m_Player.GetItemAccessor();
		if (m_Owned && accessor)
			accessor.HideItemInHands(true);
		foreach (DZ_WS_PredatorVisualPart part: m_WeaponParts)
		{
			EntityAI entity = part.m_Entity;
			while (entity && entity != m_Weapon)
				entity = entity.GetHierarchyParent();
			if (entity == m_Weapon)
				part.ReassertOwnedInvisibility();
		}
		if (!m_ReportedFrame)
		{
			Print(string.Format("[DZ_WS_Predator] Remote held weapon post-frame diagnostic: type=%1 trackedParts=%2", m_Weapon.GetType(), m_WeaponParts.Count()));
			m_ReportedFrame = true;
		}
	}

	void Refresh()
	{
		if (!m_Player || m_Player.ToDelete())
			return;
		HumanItemAccessor accessor = m_Player.GetItemAccessor();
		EntityAI held = m_Player.GetEntityInHands();
		if (!held || !held.IsWeapon())
			return;
		if (!accessor)
		{
			ReportHandState(held, false);
			return;
		}

		bool alreadyHidden = accessor.IsItemInHandsHidden();
		if (!alreadyHidden)
		{
			accessor.HideItemInHands(true);
			if (accessor.IsItemInHandsHidden())
				m_Owned = true;
			else
				Error("[DZ_WS_Predator] Could not hide remote player's held weapon");
		}
		ReportHandState(held, accessor.IsItemInHandsHidden());
	}

	protected void ReportHandState(EntityAI held, bool accessorHidden)
	{
		bool weaponVisible = held.IsFlagSet(EntityFlags.VISIBLE);
		string weaponType = held.GetType();
		if (m_DZ_WS_HasReportedHandState && m_DZ_WS_LastWeaponType == weaponType && m_DZ_WS_LastAccessorHidden == accessorHidden && m_DZ_WS_LastWeaponVisible == weaponVisible)
			return;

		Print(string.Format("[DZ_WS_Predator] Remote held weapon state: type=%1 accessorHidden=%2 entityVisible=%3", weaponType, accessorHidden, weaponVisible));
		m_DZ_WS_HasReportedHandState = true;
		m_DZ_WS_LastWeaponType = weaponType;
		m_DZ_WS_LastAccessorHidden = accessorHidden;
		m_DZ_WS_LastWeaponVisible = weaponVisible;
	}

	void Restore()
	{
		m_WeaponParts.Clear();
		m_Weapon = null;
		if (!m_Player || m_Player.ToDelete())
			return;
#ifndef SERVER
		m_Player.DZ_WS_SetFrameHiddenHands(null);
#endif
		if (!m_Owned)
			return;
		HumanItemAccessor accessor = m_Player.GetItemAccessor();
		if (accessor && accessor.IsItemInHandsHidden() && !m_Player.IsSwimming() && !m_Player.IsClimbingLadder() && !m_Player.IsInVehicle() && !m_Player.AnimCommandCheck(HumanMoveCommandID.CommandSwim | HumanMoveCommandID.CommandLadder | HumanMoveCommandID.CommandVehicle))
			accessor.HideItemInHands(false);
		m_Owned = false;
		m_DZ_WS_HasReportedHandState = false;
		m_DZ_WS_LastWeaponType = "";
	}
}

class DZ_WS_PredatorCloakVisuals
{
	static const float RANGE = 200;
	static const bool EXPERIMENTAL_STRONGER_HAZE = true;
	static const bool EXPERIMENTAL_WAVE_SURFACE = true;
	static const bool EXPERIMENTAL_ANIMATED_CLOAK_TEXTURE = true;
	static const bool EXPERIMENTAL_AB_COLOR_DIAGNOSTIC = true;
	static const string MATERIAL_A = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorCloakA.rvmat";
	static const string MATERIAL_B = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorCloakB.rvmat";
	static const string MATERIAL_DIAGNOSTIC_A = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorDiagnosticA.rvmat";
	static const string MATERIAL_DIAGNOSTIC_B = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorDiagnosticB.rvmat";
	static const string MATERIAL_WAVE_0 = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorWave0.rvmat";
	static const string MATERIAL_WAVE_1 = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorWave1.rvmat";
	static const string MATERIAL_WAVE_2 = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorWave2.rvmat";
	static const string MATERIAL_WAVE_3 = "DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorWave3.rvmat";
	static const string TEXTURE = "#(argb,8,8,3)color(0.55,0.65,0.7,0.24,CA)";
	static const string BACKPACK_MATERIAL = "YRTSK_Predator_FREE\\data\\bp.rvmat";
	static const string BACKPACK_TEXTURE = "YRTSK_Predator_FREE\\data\\BP_co.paa";

	protected ref array<ref DZ_WS_PredatorVisualPart> m_Parts = new array<ref DZ_WS_PredatorVisualPart>;
	protected ref array<ref DZ_WS_PredatorVisualPart> m_InvisibleParts = new array<ref DZ_WS_PredatorVisualPart>;
	protected ref array<EntityAI> m_HiddenHeads = new array<EntityAI>;
	protected ref array<ref DZ_WS_PredatorCloakHazeTarget> m_HazeTargets = new array<ref DZ_WS_PredatorCloakHazeTarget>;
	protected ref array<ref DZ_WS_PredatorCloakHiddenHands> m_HiddenHands = new array<ref DZ_WS_PredatorCloakHiddenHands>;
	protected float m_ScanTimer;
	protected float m_FlickerTimer;
	protected float m_TextureTimer;
	protected bool m_Flicker;
	protected int m_WaveFrame;
	protected int m_TextureFrame;

	protected string GetCloakTexture()
	{
		if (EXPERIMENTAL_ANIMATED_CLOAK_TEXTURE && EXPERIMENTAL_WAVE_SURFACE)
			return string.Format("DZ_WS_Gear_Enhancements\\Predator\\Data\\Cloak\\PredatorRipple%1_ca.paa", m_TextureFrame);
		return TEXTURE;
	}

	void Update(PlayerBase viewer, float delta)
	{
		if (!viewer)
		{
			Clear();
			return;
		}
		m_ScanTimer += delta;
		m_FlickerTimer += delta;
		if (EXPERIMENTAL_ANIMATED_CLOAK_TEXTURE && EXPERIMENTAL_WAVE_SURFACE)
		{
			m_TextureTimer += delta;
			if (m_TextureTimer >= 0.15)
			{
				m_TextureTimer = 0;
				m_TextureFrame = (m_TextureFrame + 1) % 8;
				string frameTexture = GetCloakTexture();
				foreach (DZ_WS_PredatorVisualPart animatedPart: m_Parts)
					animatedPart.SetTexture(frameTexture);
			}
		}
		if (EXPERIMENTAL_WAVE_SURFACE && m_FlickerTimer >= 0.3)
		{
			m_FlickerTimer = 0;
			m_WaveFrame = (m_WaveFrame + 1) % 4;
		}
		else if (!EXPERIMENTAL_WAVE_SURFACE && m_FlickerTimer >= 0.8)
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
		array<EntityAI> invisible = new array<EntityAI>;
		array<EntityAI> heads = new array<EntityAI>;
		array<PlayerBase> cloakedPlayers = new array<PlayerBase>;
		array<PlayerBase> hiddenHands = new array<PlayerBase>;
		GetGame().GetObjectsAtPosition3D(GetGame().GetCurrentCameraPosition(), RANGE, objects, cargo);
		CollectPlayer(viewer, visuals, invisible, heads, cloakedPlayers);
		foreach (Object object: objects)
		{
			PlayerBase player = PlayerBase.Cast(object);
			if (player && player != viewer)
			{
				CollectPlayer(player, visuals, invisible, heads, cloakedPlayers);
				EntityAI held = player.GetEntityInHands();
				if (player.DZ_WS_IsCloaked() && held && held.IsWeapon())
					hiddenHands.Insert(player);
			}
		}

		UpdateHaze(cloakedPlayers);
		UpdateHiddenHands(hiddenHands);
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
		string texture = GetCloakTexture();
		if (EXPERIMENTAL_WAVE_SURFACE)
		{
			switch (m_WaveFrame)
			{
				case 0: material = MATERIAL_WAVE_0; break;
				case 1: material = MATERIAL_WAVE_1; break;
				case 2: material = MATERIAL_WAVE_2; break;
				case 3: material = MATERIAL_WAVE_3; break;
			}
		}
		else if (m_Flicker)
			material = MATERIAL_B;
		if (!EXPERIMENTAL_WAVE_SURFACE && EXPERIMENTAL_AB_COLOR_DIAGNOSTIC)
		{
			if (m_Flicker)
				material = MATERIAL_DIAGNOSTIC_B;
			else
				material = MATERIAL_DIAGNOSTIC_A;
		}
		for (int i = m_Parts.Count() - 1; i >= 0; i--)
		{
			if (!m_Parts[i].m_Entity || visuals.Find(m_Parts[i].m_Entity) == -1)
			{
				m_Parts[i].Restore();
				m_Parts.Remove(i);
			}
		}
		for (int hiddenIndex = m_InvisibleParts.Count() - 1; hiddenIndex >= 0; hiddenIndex--)
		{
			if (!m_InvisibleParts[hiddenIndex].m_Entity || invisible.Find(m_InvisibleParts[hiddenIndex].m_Entity) == -1)
			{
				m_InvisibleParts[hiddenIndex].Restore();
				m_InvisibleParts.Remove(hiddenIndex);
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
				found.SetTexture(texture);
				found.RefreshCloak();
			}
			else if (entity.GetType() == "YRTSK_Predator_FREE_Backpack")
				m_Parts.Insert(new DZ_WS_PredatorVisualPart(entity, material, false, texture, true, "1_Backpack", BACKPACK_MATERIAL, BACKPACK_TEXTURE));
			else
				m_Parts.Insert(new DZ_WS_PredatorVisualPart(entity, material, false, texture, true));
		}
		foreach (EntityAI hiddenEntity: invisible)
		{
			DZ_WS_PredatorVisualPart hiddenPart;
			foreach (DZ_WS_PredatorVisualPart trackedHidden: m_InvisibleParts)
			{
				if (trackedHidden.m_Entity == hiddenEntity)
				{
					hiddenPart = trackedHidden;
					break;
				}
			}
			if (hiddenPart)
				hiddenPart.RefreshCloak();
			else
				m_InvisibleParts.Insert(new DZ_WS_PredatorVisualPart(hiddenEntity, "", true, TEXTURE, true, "", "", "", true));
		}
		foreach (DZ_WS_PredatorCloakHiddenHands remoteHands: m_HiddenHands)
		{
			array<EntityAI> handEntities = new array<EntityAI>;
			EntityAI weapon;
			if (remoteHands.m_Player && !remoteHands.m_Player.ToDelete())
				weapon = remoteHands.m_Player.GetEntityInHands();
			if (weapon && weapon.IsWeapon())
				CollectParts(weapon, handEntities);
			else
				weapon = null;
			remoteHands.SetWeaponParts(weapon, handEntities, m_InvisibleParts);
		}
	}

	protected void UpdateHiddenHands(array<PlayerBase> players)
	{
		for (int i = m_HiddenHands.Count() - 1; i >= 0; i--)
		{
			DZ_WS_PredatorCloakHiddenHands previous = m_HiddenHands[i];
			if (!previous.m_Player || previous.m_Player.ToDelete() || players.Find(previous.m_Player) == -1)
			{
				previous.Restore();
				m_HiddenHands.Remove(i);
			}
		}
		foreach (PlayerBase player: players)
		{
			DZ_WS_PredatorCloakHiddenHands found = null;
			foreach (DZ_WS_PredatorCloakHiddenHands hidden: m_HiddenHands)
			{
				if (hidden.m_Player == player)
				{
					found = hidden;
					break;
				}
			}
			if (!found)
			{
				found = new DZ_WS_PredatorCloakHiddenHands(player);
				m_HiddenHands.Insert(found);
			}
			found.Refresh();
		}
	}

	protected void CollectPlayer(PlayerBase player, array<EntityAI> visuals, array<EntityAI> invisible, array<EntityAI> heads, array<PlayerBase> cloakedPlayers)
	{
		if (player.m_CharactersHead && !player.m_CharactersHead.ToDelete() && DZ_WS_PredatorProtection.HasCompleteSet(player))
			heads.Insert(player.m_CharactersHead);
		if (!player.DZ_WS_IsCloaked())
			return;
		cloakedPlayers.Insert(player);
		visuals.Insert(player);
		if (player.m_CharactersHead && !player.m_CharactersHead.ToDelete())
			visuals.Insert(player.m_CharactersHead);
		EntityAI hands = player.GetEntityInHands();
		if (hands && hands.IsWeapon())
			CollectParts(hands, invisible);
		GameInventory inventory = player.GetInventory();
		if (inventory)
		{
			CollectParts(inventory.FindAttachmentByName("Vest"), invisible);
			CollectParts(inventory.FindAttachmentByName("Hips"), invisible);
			CollectFirearms(player, invisible);
			for (int slotIndex = 0; slotIndex < inventory.AttachmentCount(); slotIndex++)
				CollectCloakParts(inventory.GetAttachmentFromIndex(slotIndex), visuals, invisible);
		}
		if (hands && !hands.IsWeapon() && invisible.Find(hands) == -1 && visuals.Find(hands) == -1)
			visuals.Insert(hands);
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
		if (EXPERIMENTAL_STRONGER_HAZE)
			power = 0.020 + 0.004 * Math.Sin(GetGame().GetTime() * 0.001);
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

	protected void CollectCloakParts(EntityAI entity, array<EntityAI> visuals, array<EntityAI> invisible)
	{
		if (!entity || entity.ToDelete() || invisible.Find(entity) != -1 || visuals.Find(entity) != -1)
			return;
		visuals.Insert(entity);
		GameInventory inventory = entity.GetInventory();
		if (!inventory)
			return;
		for (int i = 0; i < inventory.AttachmentCount(); i++)
			CollectCloakParts(inventory.GetAttachmentFromIndex(i), visuals, invisible);
	}

	protected void CollectFirearms(EntityAI entity, array<EntityAI> invisible)
	{
		if (!entity || entity.ToDelete())
			return;
		if (entity.IsWeapon())
		{
			CollectParts(entity, invisible);
			return;
		}
		GameInventory inventory = entity.GetInventory();
		if (!inventory)
			return;
		for (int i = 0; i < inventory.AttachmentCount(); i++)
			CollectFirearms(inventory.GetAttachmentFromIndex(i), invisible);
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
		foreach (DZ_WS_PredatorCloakHiddenHands hiddenHands: m_HiddenHands)
			hiddenHands.Restore();
		m_HiddenHands.Clear();
		foreach (DZ_WS_PredatorCloakHazeTarget haze: m_HazeTargets)
			haze.Clear();
		m_HazeTargets.Clear();
		foreach (DZ_WS_PredatorVisualPart part: m_Parts)
			part.Restore();
		m_Parts.Clear();
		foreach (DZ_WS_PredatorVisualPart hiddenPart: m_InvisibleParts)
			hiddenPart.Restore();
		m_InvisibleParts.Clear();
		foreach (EntityAI head: m_HiddenHeads)
		{
			if (head && !head.ToDelete())
				head.SetInvisible(false);
		}
		m_HiddenHeads.Clear();
		m_ScanTimer = 0;
	}
}
