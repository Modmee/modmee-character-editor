#pragma once
// Supplemental age evidence for stock people, independent of the picker.
// Each match requires the stock model key, item and its only state. Source
// variations tag these parts as heads. The catalogue independently maps the
// items to 378ad10c. Only the grown build and adult age fields count.
// Model names document the key, never the person's age. No label matching.
namespace stock_heads {
enum class Evidence { absent, verified, conflicting };
Evidence lookup(uint64_t model, uint32_t h, uint32_t v)
{
    switch (h) {
    case 0x05dd88f6u:  // head_fr1_lat_000_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x205a40d736513aebULL:  // css_surcrd_f_00
        case 0x28fc1def4a2111adULL:  // s_f_x_ct_tattooparlour_casual_mixed_low_00
        case 0x8050969beb47098fULL:  // a_f_y_aa_localnightlife_sexy_mixed_mid_00
        case 0x88a5307e98ed8a22ULL:  // m_clb_party_f_00
        case 0xbf3d04d600f9de1bULL:  // s_f_x_yh_yhotelstafffrontdesk_00
        case 0xd507b1e6ed90a635ULL:  // g_f_m_guardia_00
        case 0xd6adaa37e2ad4770ULL:  // m_mny_car_f_00
        case 0xe38b33a0332ac182ULL:  // m_air_beach_f_00
        case 0xf78bb15d0a04c78bULL:  // m_bil_fun_f_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0x0bf4b2ddu:  // head_mr1_lat_005_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x02e31381454d4342ULL:  // m_bil_preci_m_02
        case 0x053929fab9425eb9ULL:  // s_m_x_rr_tattooparlour_casual_mixed_low_00
        case 0x0668f2b9dc3565bcULL:  // csc_srs_meet_m_01
        case 0x1a38f51c9bfa7127ULL:  // ie_bnkrg_m_00
        case 0x22eac394b6342fa6ULL:  // a_m_y_aa_basketball_sport_mixed_mid_00
        case 0x2d0764b63ae0cb7eULL:  // a_m_y_aa_streetwear_casual_mixed_mid_00
        case 0x3013e87c68e654f0ULL:  // m_bil_pent_outro_m_00
        case 0x4554dd7544d4916dULL:  // a_m_x_aa_activewear_sport_mixed_mid_00
        case 0x4587df88fa05e4bdULL:  // cmp_boaty_m_00
        case 0x4a444eb2be64b280ULL:  // csc_trh_plane_m_00
        case 0x62c86979ae80e1baULL:  // s_m_x_sy_clipfade_00
        case 0x6bafd28370729341ULL:  // a_m_y_aa_localsexy_swim_athletic_mid_00
        case 0x70b312e416b5e7caULL:  // m_mny_party_m_01
        case 0x72ead4a78a790245ULL:  // a_m_y_aa_touristbeachpop_sexy_mixed_mid_00
        case 0x81702ec607cce444ULL:  // m_int_prolo_m_00
        case 0x8722b2ce665ebc7dULL:  // a_m_y_aa_localnightlife_sexy_mixed_mid_00
        case 0x9105b3ecc14c7a49ULL:  // m_rob_boat_m_01
        case 0x9b8f59e159d086e2ULL:  // m_clb_heli_m_00
        case 0xc5845f6cf45af059ULL:  // m_ban_carte_m_01
        case 0xd3526c0b063c80e6ULL:  // m_ban_carte_m_00
        case 0xe29f89f31d9cfbdaULL:  // s_m_x_yh_yhotelstaffsecurityinterior_00
        case 0xf4c175fb18a96af4ULL:  // s_m_x_bv_abetteryousalon_00
        case 0xf696e2e66386f821ULL:  // m_bil_fun_m_00
        case 0xf6fe62b2b303e5c2ULL:  // m_mny_escrt_m_00
        case 0xfffee4deef28b002ULL:  // s_m_x_aa_shopkeeperthrifthip_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0x6b1ffa92u:  // head_mr1_lat_000_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x13bb5f7616899f6dULL:  // a_m_y_aa_genpop_casual_mixed_mid_00
        case 0x1ec70c8625d4561bULL:  // a_m_y_aa_nudistswingersexy_nude_mixed_mid_00
        case 0x25aaf93c4a9f21e7ULL:  // m_clb_tower_m_00
        case 0x4554dd7544d4916dULL:  // a_m_x_aa_activewear_sport_mixed_mid_00
        case 0x4587df88fa05e4bdULL:  // cmp_boaty_m_00
        case 0x478d42b8b5df26ddULL:  // m_bil_pick_m_01
        case 0x6b90ba9b7e0c8552ULL:  // m_coa_ship_m_00
        case 0x6bafd28370729341ULL:  // a_m_y_aa_localsexy_swim_athletic_mid_00
        case 0x70b312e416b5e7caULL:  // m_mny_party_m_01
        case 0x8663b8e201a1154eULL:  // a_m_x_aa_genpopfitness_sport_mixed_mid_00
        case 0xa818def90575e389ULL:  // s_m_m_dirtycops_01
        case 0xb674a8928057eb95ULL:  // m_ant_chase_m_00
        case 0xd2cb84cb3d5c4438ULL:  // s_m_x_aa_cellericatenders_00
        case 0xd9a837f1d496ec8bULL:  // a_m_y_aa_tourist_sexy_mixed_mid_00
        case 0xdcbf5a4d7c7a6d20ULL:  // m_air_final_m_02
        case 0xe29f89f31d9cfbdaULL:  // s_m_x_yh_yhotelstaffsecurityinterior_00
        case 0xf4c175fb18a96af4ULL:  // s_m_x_bv_abetteryousalon_00
        case 0xf56db4c5ed030c5eULL:  // s_m_x_yh_yhotelstafffrontdesk_00
        case 0xf696e2e66386f821ULL:  // m_bil_fun_m_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0x8766e96eu:  // head_mr1_lat_004_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x2d0764b63ae0cb7eULL:  // a_m_y_aa_streetwear_casual_mixed_mid_00
        case 0x34af2eecfa13bbaeULL:  // s_m_x_ha_kurtsbarber_00
        case 0x35378e080459456fULL:  // ie_smgrb_m_00
        case 0x45732f5a8e0266a2ULL:  // ex_secreprt_m_00
        case 0x68c7e4e2f56ce1fcULL:  // a_m_y_aa_hipsterarty_casual_mixed_mid_00
        case 0x6bafd28370729341ULL:  // a_m_y_aa_localsexy_swim_athletic_mid_00
        case 0x6bf4635cb7e301f1ULL:  // a_m_y_aa_nightlife_sexy_mixed_mid_00
        case 0x70b312e416b5e7caULL:  // m_mny_party_m_01
        case 0x8722b2ce665ebc7dULL:  // a_m_y_aa_localnightlife_sexy_mixed_mid_00
        case 0xa818def90575e389ULL:  // s_m_m_dirtycops_01
        case 0xad1e45f84bbcb6c0ULL:  // g_m_m_guardia_ldr_00
        case 0xc5845f6cf45af059ULL:  // m_ban_carte_m_01
        case 0xd3526c0b063c80e6ULL:  // m_ban_carte_m_00
        case 0xe0448f13243a322eULL:  // cti_deal_errc_m_00
        case 0xf4c175fb18a96af4ULL:  // s_m_x_bv_abetteryousalon_00
        case 0xf696e2e66386f821ULL:  // m_bil_fun_m_00
        case 0xf7a6c86f38cffd2dULL:  // s_m_x_cellerica_security_01
        case 0xfcb2c15a352c36c0ULL:  // m_clb_scuff_m_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0x8cb75b7cu:  // head_mr1_nat_006_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0xbc385c3d47ec9e43ULL:  // a_m_x_aa_genpoprural_mixed_mixed_mid_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0xa31af1d1u:  // head_mr1_lat_001_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x103020a1f7115084ULL:  // ie_cjbit_m_00
        case 0x326d9d8326b0aab7ULL:  // m_bil_final_m_00
        case 0x40c17c1590b37ebeULL:  // s_m_x_yh_yhotelstaffsecurityexterior_00
        case 0x4587df88fa05e4bdULL:  // cmp_boaty_m_00
        case 0x5b8abc5ec9bca199ULL:  // m_clb_promo_m_01
        case 0x6bafd28370729341ULL:  // a_m_y_aa_localsexy_swim_athletic_mid_00
        case 0x6bf4635cb7e301f1ULL:  // a_m_y_aa_nightlife_sexy_mixed_mid_00
        case 0x70b312e416b5e7caULL:  // m_mny_party_m_01
        case 0x8722b2ce665ebc7dULL:  // a_m_y_aa_localnightlife_sexy_mixed_mid_00
        case 0xa5899e852304550dULL:  // a_m_y_aa_touristeuro_nightlife_mixed_mid_00
        case 0xad1e45f84bbcb6c0ULL:  // g_m_m_guardia_ldr_00
        case 0xd2cb84cb3d5c4438ULL:  // s_m_x_aa_cellericatenders_00
        case 0xdcbf5a4d7c7a6d20ULL:  // m_air_final_m_02
        case 0xe5e145b818aed074ULL:  // s_m_x_aa_countryclubstaffbar_00
        case 0xece74ba1ce154a4bULL:  // m_ban_setup_m_00
        case 0xf66bcdb7f4784504ULL:  // csc_stu_party_m_00
        case 0xf696e2e66386f821ULL:  // m_bil_fun_m_00
        case 0xfcb2c15a352c36c0ULL:  // m_clb_scuff_m_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0xb26c5af4u:  // head_mr1_nat_002_y
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x27efb0709dcd95bbULL:  // s_m_x_aa_attractionstaffzookeeper_00
        case 0xbc385c3d47ec9e43ULL:  // a_m_x_aa_genpoprural_mixed_mixed_mid_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0xb84aa372u:  // head_mr1_nat_002_o
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0xbc385c3d47ec9e43ULL:  // a_m_x_aa_genpoprural_mixed_mixed_mid_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0xc1edd2fdu:  // head_fr1_lat_003_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x09277d92126e5cdbULL:  // m_clb_promo_f_00
        case 0x2a46f54d26bb9102ULL:  // m_mny_escrt_f_00
        case 0x355c5af5d2e876c4ULL:  // m_clb_scuff_f_00
        case 0x5afe11b347f51e5bULL:  // csc_eco_moint_f_00
        case 0x71a10020c10a07d7ULL:  // ie_bkglf_f_00
        case 0x88a5307e98ed8a22ULL:  // m_clb_party_f_00
        case 0xa7f4dbf26a16394bULL:  // s_f_x_ha_tattoopatron_00
        case 0xbeb10db4355073c8ULL:  // s_f_x_yh_yhotelstaffconcierge_00
        case 0xd6adaa37e2ad4770ULL:  // m_mny_car_f_00
        case 0xda38b803052ade88ULL:  // a_f_y_aa_streetwear_casual_mixed_mid_00
        case 0xdd02db0f61e4bb6fULL:  // a_f_x_aa_hiker_casual_mixed_mid_00
        case 0xe40e6405a4e8de3cULL:  // s_f_y_aa_dancernine1ninecuban_00
        case 0xf40449acf1e3bee4ULL:  // a_f_y_aa_touristbeachpop_sexy_mixed_mid_00
        case 0xf46587d7c52ead08ULL:  // csc_dig_data_f_00
        case 0xf78bb15d0a04c78bULL:  // m_bil_fun_f_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0xd8db12f2u:  // head_fr1_lat_001_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x118cb1f954bad665ULL:  // m_bil_preci_f_00
        case 0x2a46f54d26bb9102ULL:  // m_mny_escrt_f_00
        case 0x2b13d818f3e5e50dULL:  // s_f_x_ha_policeambient_00
        case 0x42f8be656d5b90eaULL:  // a_f_y_aa_nightlife_sexy_mixed_mid_00
        case 0x6de15b100c56bf74ULL:  // a_f_x_aa_cellericaexecutive_mixed_mixed_mid_00
        case 0x913977d9fa7b59d3ULL:  // act_streetracer_f_00
        case 0xb2c8eebb939debcbULL:  // ie_esctm_f_00
        case 0xbf0d36f6d7dfac0eULL:  // a_f_y_aa_touristsexy_swim_mixed_mid_00
        case 0xe40e6405a4e8de3cULL:  // s_f_y_aa_dancernine1ninecuban_00
        case 0xed02678444710792ULL:  // csc_stu_stadm_f_00
        case 0xf78bb15d0a04c78bULL:  // m_bil_fun_f_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0xdd2c4a8du:  // head_fr1_lat_005_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x3b763edc1c2fda03ULL:  // csc_stu_stn06_f_00
        case 0x61477a5101a7e036ULL:  // csc_mom_flip_f_00
        case 0x8050969beb47098fULL:  // a_f_y_aa_localnightlife_sexy_mixed_mid_00
        case 0x88a5307e98ed8a22ULL:  // m_clb_party_f_00
        case 0x99582c974d63c7ffULL:  // m_air_tail_f_00
        case 0x9ed89142ac2a8831ULL:  // cmp_dstrc_f_01
        case 0xd507b1e6ed90a635ULL:  // g_f_m_guardia_00
        case 0xdb9c4e8b79f22e6bULL:  // ie_atmfc_f_00
        case 0xf78bb15d0a04c78bULL:  // m_bil_fun_f_00
        case 0xf8f1e574579fd5c0ULL:  // sfh_taxi_f_00
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    case 0xdfc0670fu:  // head_fr1_lat_002_m
        if (v != 0x44e21c90u) return Evidence::conflicting;
        switch (model) {
        case 0x05fe32fb3876d61dULL:  // a_f_m_aa_corporate_formal_mixed_high_00
        case 0x1019a932c47d266cULL:  // s_f_y_aa_attractionsstaff_00
        case 0x1fcbb1c72c678314ULL:  // s_f_x_aa_speedwaystaff_00
        case 0x2f494440329fbce4ULL:  // a_f_x_aa_localrefined_nightlife_mixed_high_00
        case 0x3e2b31c15c7bd04dULL:  // a_f_y_aa_hypebeast_casual_mixed_high_00
        case 0x47dd661853aed69aULL:  // m_air_truck_f_00
        case 0x66390f6245f3279dULL:  // m_air_hack_f_00
        case 0x8050969beb47098fULL:  // a_f_y_aa_localnightlife_sexy_mixed_mid_00
        case 0xa2ba3ccb97f41210ULL:  // a_f_x_aa_genpopcuban_casual_mixed_mid_00
        case 0xcc485e52964117ddULL:  // a_f_y_aa_localbeachpop_sexy_mixed_mid_00
        case 0xda38b803052ade88ULL:  // a_f_y_aa_streetwear_casual_mixed_mid_00
        case 0xdab425207bd86202ULL:  // m_bil_pick_f_02
            return Evidence::verified;
        default: return Evidence::conflicting;
        }
    default: return Evidence::absent;
    }
}

// Slot-only records are never positive evidence. Detect a second head even
// when replaying a saved record before the live item table is available.
bool other_head(uint32_t h)
{
    static constexpr uint32_t ids[] = {
        0x012ae842u, 0x03f2f9f0u, 0x06143962u, 0x0a532f68u, 0x144e6ee3u, 0x147c7e03u,
        0x1c2a333bu, 0x1ffa54dcu, 0x202cc73fu, 0x2e72e046u, 0x32711341u, 0x39a585a5u,
        0x3d588029u, 0x4086335au, 0x41ac7477u, 0x41e57eb5u, 0x43ca89c6u, 0x45f0f303u,
        0x50eb512du, 0x532af37du, 0x7409f59du, 0x85c15778u, 0x8f39af81u, 0x910aa455u,
        0x91a9d0a0u, 0x99ea202bu, 0x9e6fd38fu, 0xa3bfa046u, 0xa4ee28a8u, 0xb24237e7u,
        0xb6693d58u, 0xb8d0ab08u, 0xbce91c42u, 0xbe3959f7u, 0xc17f02feu, 0xc28615a3u,
        0xc60acf0du, 0xc8e053beu, 0xd1643a46u, 0xe0a0fc1fu, 0xe2cebd81u, 0xf01f2331u,
        0xf645ea35u,
    };
    return std::binary_search(std::begin(ids), std::end(ids), h);
}

struct Check {
    Item seen{};
    bool verified = false;
    bool read(uint64_t model, Item i, bool headSlot = false)
    {
        if (!i.h || std::binary_search(std::begin(zt::CHILD_ITEMS), std::end(zt::CHILD_ITEMS), i.h))
            return false;
        const auto extra = lookup(model, i.h, i.v);
        if (extra == Evidence::conflicting) return false;
        const bool adult = extra == Evidence::verified ||
            std::binary_search(std::begin(zt::HEADS), std::end(zt::HEADS), i.h);
        if (adult || headSlot || other_head(i.h)) {
            if (seen.h && !(seen == i)) return false;
            seen = i;
            verified = adult;
        }
        return true;
    }
};

// Whole-look capture merges equal item IDs, giving the appearance's state
// priority. Check before deduplication so a disagreeing head cannot vanish.
bool consistent(uint64_t model, const std::vector<Item>& outfit, const std::vector<Item>& appearance)
{
    Check check;
    for (auto i : outfit) if (!check.read(model, i)) return false;
    for (auto i : appearance) if (!check.read(model, i)) return false;
    return true;
}

bool valid(uint64_t model, const std::vector<Item>& items)
{
    if (!model || model_child(model) || items.empty()) return false;
    Check check;
    for (auto i : items)
        if (!check.read(model, i)) return false;
    return check.verified || model_adult(model);
}
} // namespace stock_heads
