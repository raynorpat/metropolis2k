"""Generate original simulation table data into ignored generated_simulation/.

Uses only stdlib and the existing PE reader. The caller supplies the original
Win95 executable and optionally its neighbouring DATA_USA IDX/DAT pair.
Generated table values are game assets and must not be committed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import tempfile

from extract_win32_rsrc import PEImage, parse_string_table

EXE_HASH = '4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0'
CORNER_HASH = 'f8047e76ddbd5451d68d989b720bcccf95e8acee15962db4a783f7fa06620203'
BUILDING_SIZE_HASH = '2121b2e0b7a982f645d92ced57479da17ee69324317f7e6b18ba02c152545018'
AVAILABILITY_HASH = '6fffc1a840c587e3e5222307ff97878bcf8de18f0a3ba589bf3f95640c96bb49'
MINIMA_HASH = 'b70d74b475bd9c0dc4573a04882b87b9841111d8348694413263cdccef4ded06'
DATA_HASH = '4f77c04815c7a09eaa1ca1663b8166d12289a14ac986c1bed082d391fdb8b2ab'
INDEX_HASH = '954a9ab70926e35847a921391acb82adc29da3fcbfca6f1fa9e27e2dcf09f8d0'
ENTITY_SPRITE_HASH = '1c4b61d72db1dc7812493479908e711bd8bad8813fe664bb442212c76245e870'
ENTITY_DIRTY_HASH = 'f154436e53e33a43f5548430e82082aca026dc7900e507733cf7443f1747d8f4'
TILE_DIRTY_HASH = '6157950a9a1c592ae308053477953962827936e0a4ab31aa5b35a63a5a7074ed'
TERRAIN_RECONSTRUCTION_HASH = '78662b2f7e8cb49548c4532c1717366012a8f68edd01cd836e7fe693cfd54b69'
NEIGHBOUR_RESOURCE_HASH = '3f7594b02ff4f8e7ff9adbc4370638d241c6e151435d085fb88ffd3355d890b6'
ENTITY_SPRITE_SEGMENTS = [
    ('base_sprites',0x4cff10,17,'h'),('minimum_zoom',0x4cff38,17,'h'),
    ('direction_frames',0x4cffa8,8,'B'),('direction_flips',0x4cffb0,8,'I'),
    ('default_frames',0x4cffd0,4,'B'),('default_flips',0x4cffd8,4,'I'),
    ('horizontal_divisor',0x4cffe8,3,'B'),('vertical_divisor',0x4cffec,3,'B'),
    ('train_routes',0x4cfff0,25,'B'),('train_alternatives',0x4d0010,8,'B'),
    ('train_frames',0x4d0018,24,'B'),('train_flips',0x4d0030,24,'B'),
    ('train_x',0x4d0048,24,'B'),('train_y',0x4d0060,24,'h')
]+[('part_offsets_'+str(i),0x4d00e8+i*4,2,'h')for i in range(8)]


def terrain_reconstruction_rules(image):
    parts,segments=[],[]
    for field,va,count,code in [('dx',0x4cf8f8,8,'h'),('dy',0x4cf910,8,'h'),('bits',0x4cf950,8,'B'),('shapes',0x4cf7e8,256,'B')]:
        size=count*struct.calcsize('<'+code);raw=image.read_rva(va-0x400000,size)
        if len(raw)!=size:raise ValueError('original terrain reconstruction segment length mismatch')
        parts.append(raw);segments.append(dict(field=field,va=f'{va:08X}',rva=f'{va-0x400000:08X}',count=count,bytes=size,
            type='signed16-le' if code=='h' else 'unsigned8',sha256=hashlib.sha256(raw).hexdigest()))
    packed=b''.join(parts)
    if len(packed)!=296 or hashlib.sha256(packed).hexdigest()!=TERRAIN_RECONSTRUCTION_HASH:
        raise ValueError('original terrain reconstruction rules length/hash mismatch')
    return packed,dict(count=296,bytes=296,type='segmented-rule-bytes',sha256=TERRAIN_RECONSTRUCTION_HASH,segments=segments)


def tile_dirty_rules(image):
    parts,segments=[],[]
    for field,va,count,code in [('surface',0x4cf4b0,72,'h'),('underground',0x4cf540,72,'h'),('corners',0x4c3f00,4,'H')]:
        size=count*2;raw=image.read_rva(va-0x400000,size)
        if len(raw)!=size:raise ValueError('original tile dirty segment length mismatch')
        parts.append(raw);segments.append(dict(field=field,va=f'{va:08X}',rva=f'{va-0x400000:08X}',count=count,bytes=size,
            type='signed16-le' if code=='h' else 'unsigned16-le',sha256=hashlib.sha256(raw).hexdigest()))
    packed=b''.join(parts)
    if len(packed)!=296 or hashlib.sha256(packed).hexdigest()!=TILE_DIRTY_HASH:
        raise ValueError('original tile dirty rules length/hash mismatch')
    return packed,dict(count=296,bytes=296,type='segmented-rule-bytes',sha256=TILE_DIRTY_HASH,segments=segments)


def entity_dirty_rules(image):
    parts,segments=[],[]
    for field,va,count,code in [('minimum_zoom',0x4cff38,17,'h'),('upper',0x4d00a0,17,'B'),
                               ('lower',0x4d00b8,17,'B'),('half_width',0x4d00d0,17,'B')]:
        size=count*struct.calcsize('<'+code);raw=image.read_rva(va-0x400000,size)
        if len(raw)!=size:raise ValueError('original entity dirty segment length mismatch')
        parts.append(raw);segments.append(dict(field=field,va=f'{va:08X}',rva=f'{va-0x400000:08X}',
            count=count,bytes=size,type='signed16-le' if code=='h' else 'unsigned8',sha256=hashlib.sha256(raw).hexdigest()))
    packed=b''.join(parts)
    if len(packed)!=85 or hashlib.sha256(packed).hexdigest()!=ENTITY_DIRTY_HASH:
        raise ValueError('original entity dirty rules length/hash mismatch')
    return packed,dict(count=85,bytes=85,type='segmented-rule-bytes',sha256=ENTITY_DIRTY_HASH,segments=segments)


def entity_sprite_rules(image):
    parts,segments=[],[]
    kinds={'h':'signed16-le','I':'unsigned32-le','B':'unsigned8'}
    for field,va,count,code in ENTITY_SPRITE_SEGMENTS:
        size=count*struct.calcsize('<'+code);raw=image.read_rva(va-0x400000,size)
        if len(raw)!=size:raise ValueError('original entity sprite segment length mismatch')
        parts.append(raw);segments.append(dict(field=field,va=f'{va:08X}',rva=f'{va-0x400000:08X}',
            count=count,bytes=size,type=kinds[code],sha256=hashlib.sha256(raw).hexdigest()))
    packed=b''.join(parts)
    if len(packed)!=319 or hashlib.sha256(packed).hexdigest()!=ENTITY_SPRITE_HASH:
        raise ValueError('original entity sprite rules length/hash mismatch')
    return packed,dict(count=319,bytes=319,type='segmented-rule-bytes',sha256=ENTITY_SPRITE_HASH,segments=segments)


def neighbour_name_resources(image):
    """Pinned English/CP1252 LoadStringA results keyed by requested UINT.

    All signed-short kinds cover every low-word string ID. Encode the inverse
    mapping here so callers use the original full UINT (including wraparound).
    Only nonempty results need storage; absent entries mean empty loads.
    """
    blocks=sorted((r for r in image.resources() if r.rtype==6),key=lambda r:r.name)
    source=b''.join(r.data for r in blocks)
    source_hash='543d411da49adaf3962adecb94137ae59faec1a641d627c32fc2a3b31278ab4a'
    if len(blocks)!=84 or any(r.language!=1033 or not isinstance(r.name,int) for r in blocks):
        raise ValueError('unsupported neighbor string resource layout/language')
    if hashlib.sha256(source).hexdigest()!=source_hash:
        raise ValueError('original neighbor string resource source hash mismatch')
    records=[]
    for block in blocks:
        for index,text in parse_string_table(block.data):
            if not text:continue
            resource_id=(block.name-1)*16+index
            kind=(resource_id-0x223)&0xffff
            if kind>=0x8000:kind-=0x10000
            requested=(kind+0x223)&0xffffffff
            raw=text.encode('cp1252')[:254] # Original LoadStringA capacity255.
            records.append((requested,raw))
    records.sort()
    packed=b''.join(struct.pack('<IH',requested,len(raw))+raw for requested,raw in records)
    if len(records)!=1048 or len(packed)!=28843 or hashlib.sha256(packed).hexdigest()!=NEIGHBOUR_RESOURCE_HASH:
        raise ValueError('original neighbor resource conversion hash mismatch')
    return packed,dict(count=len(records),bytes=len(packed),type='uint32-length16-ansi-records',
        language=1033,code_page=1252,capacity=255,source_sha256=source_hash,sha256=NEIGHBOUR_RESOURCE_HASH)


def notice_resource(directory,resource_id,code,source_digest,digest,kind):
    """Optional original DATA_USA pair; partial/changed supplied assets fail."""
    index_path,data_path=directory/'DATA_USA.IDX',directory/'DATA_USA.DAT'
    if not index_path.exists() and not data_path.exists():return None,None
    if not index_path.is_file() or not data_path.is_file():raise ValueError('DATA_USA requires both IDX and DAT')
    index,data=index_path.read_bytes(),data_path.read_bytes()
    if hashlib.sha256(index).hexdigest()!=INDEX_HASH or hashlib.sha256(data).hexdigest()!=DATA_HASH:
        raise ValueError('unsupported DATA_USA source SHA-256')
    records=list(struct.iter_unpack('<II',index))
    position=next(i for i,(resource,_) in enumerate(records) if resource==resource_id)
    offset=records[position][1];end=records[position+1][1] if position+1<len(records) else len(data)
    raw=data[offset:end]
    if len(raw)!=160 or hashlib.sha256(raw).hexdigest()!=source_digest:
        raise ValueError('DATA_USA notice resource length/hash mismatch')
    values=struct.unpack('>80'+code,raw)
    if hashlib.sha256(struct.pack('<80'+code,*values)).hexdigest()!=digest:
        raise ValueError('DATA_USA notice conversion hash mismatch')
    return values,dict(resource_id=resource_id,offset=offset,count=80,bytes=160,type=kind,
                       source_sha256=hashlib.sha256(raw).hexdigest(),sha256=digest)


def notice_priorities(directory):
    return notice_resource(directory,1004,'h',
        '7b10d8d2b15119b094801f36f78111301ea1bd129fe3f0d77d4a54e8b5046ad1',
        '74f8a0b1ef4a40b0ac154ac204bda126fd3bd6b527118f6518d62d9c470b435f','signed16-be-to-le')


def notice_decay_rates(directory):
    return notice_resource(directory,1005,'H',
        '442d87b6de11bfd49c6f85a4279e958c70dec088e7a5a99b3643ae221b41d12f',
        '716769a5bfe9cfd25a1b9628e347aa9f53c7d5c3e961cd966b42b29db087872b','unsigned16-be-to-le')


def generate(exe: Path, out_dir: Path):
    exe, out_dir = exe.resolve(), out_dir.resolve()
    if out_dir.name != 'generated_simulation':
        raise ValueError('table output directory must be named generated_simulation')
    header = out_dir / 'SimulationTables.generated.h'
    manifest = out_dir / 'manifest.json'
    for target in (header, manifest):
        for source in (exe,exe.parent/'DATA_USA.IDX',exe.parent/'DATA_USA.DAT'):
            if source.exists() and (target.resolve()==source or (target.exists() and target.samefile(source))):
                raise ValueError('generated output cannot overwrite the supplied executable or data')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != EXE_HASH:
        raise ValueError('unsupported executable SHA-256; expected pinned Win95 demo')
    notices,notice_metadata=notice_priorities(exe.parent)
    decays,decay_metadata=notice_decay_rates(exe.parent)
    image = PEImage(payload)
    pe_offset = struct.unpack_from('<I', payload, 0x3c)[0]
    image_base = struct.unpack_from('<I', payload, pe_offset + 24 + 28)[0]
    if image_base != 0x400000:
        raise ValueError('expected original image base00400000')
    table = image.read_rva(0x4cf180 - image_base, 64)
    if len(table) != 64 or hashlib.sha256(table).hexdigest() != MINIMA_HASH:
        raise ValueError('original graph minima length/hash mismatch')
    values = struct.unpack('<16i', table)
    availability = image.read_rva(0x4d13f0 - image_base, 72)
    if len(availability) != 72 or hashlib.sha256(availability).hexdigest() != AVAILABILITY_HASH:
        raise ValueError('original availability masks length/hash mismatch')
    masks = struct.unpack('<18I', availability)
    size_table = image.read_rva(0x4d0548 - image_base, 288)
    if len(size_table) != 288 or hashlib.sha256(size_table).hexdigest() != BUILDING_SIZE_HASH:
        raise ValueError('original building sizes length/hash mismatch')
    sizes = struct.unpack('<144h', size_table)
    corner_table = image.read_rva(0x4c3f08 - image_base, 32)
    if len(corner_table) != 32 or hashlib.sha256(corner_table).hexdigest() != CORNER_HASH:
        raise ValueError('original corner markers length/hash mismatch')
    corners = struct.unpack('<16H', corner_table)
    zone_headers, zone_metadata = [], {}
    for symbol, key, va, count, code, kind, digest, extra in [
        ('kEntityCreationNeighbours','entity_creation_neighbours',0x4d0108,24,'h','signed16-le',
         'e9e5be38ffd74ba584ca4944edb6e3807c45b48f74b1b963c71ebd45c8c5b234',{}),
        ('kEntityRouteRules','entity_route_rules',0x4d01a0,24,'B','unsigned8',
         'f0142f1edc3ef461422230fc942734aada3b3d88047bb5c750bf7d325370c729',{}),
        ('kSpecialPierDirections','special_pier_directions',0x4cf448,8,'h','signed16-le',
         '5234fbdc44443e2b1dcc0bac157a22c24e4fe5133671a73ea7ff972792fab400',{}),
        ('kBuildingMetadataKinds','building_metadata_kinds',0x4cfbf0,58,'B','unsigned8',
         '012ae7c62bf124c17357bef2f51efbe456cfca43e85c21549bd39505d0279689',{}),
        ('kGrowthBuildingRules','growth_building_rules',0x4cf3e6,82,'B','unsigned8',
         'bb738b0588821ba9a5f6de019b2379cc988da35bd9355d742954c12be0be9a1a',{}),
        ('kGrowthTransportRules','growth_transport_rules',0x4d03f0,48,'B','unsigned8',
         'af077a90958abfe0b38c083856fb700c54ce1f1cc5c24af0e5d9d8a339134921',{}),
        ('kSettlementFactors','settlement_factors',0x4d1d40,16,'h','signed16-le',
         'f47d9a0f37bdd53421813ecbcd34eaca716d5035e6ba85e732e8ae9ae60f9da1',{}),
        ('kPlantRenewalIndices','plant_renewal_indices',0x4cfe46,7,'h','signed16-le',
         '8df86aa7ae4473fd9bf7ed7d74b258ddb4cd0ef1c27c5361429d6064fcd2d9e0',{}),
        ('kPlantPricePrefix','plant_price_prefix',0x4c3c08,11,'i','signed32-le',
         'fc7b240269a2696854ec9ef36e96e842fcf175ba9e1319d6f64c957aef6b8117',{}),
        ('kEventDivisors','event_divisors',0x4d1798,4,'h','signed16-le',
         '82c720521d3e5e7968ccf6c84f680c4ab76d71b76ff580c8095d46ef0bde92db',{}),
        ('kCityAdvisoryResources','city_advisory_resources',0x4d1748,15,'I','unsigned32-le',
         'c44302cd0c819ead94ddcd41bce7089e213ce7c3717b019b4a7577ce58e6b571',{}),
        ('kSevereWeatherResources','severe_weather_resources',0x4d1788,3,'I','unsigned32-le',
         '59ec27d7a89005d771233072b1b1083cb126f3659bb7765634c417049ccdcf69',{}),
        ('kMilestoneThresholds','milestone_thresholds',0x4ce8d4,11,'I','unsigned32-le',
         '065da9b561af6461f8104bd6a8b18e9b56c073ac72c48884904bf2548d5801e8',{}),
        ('kWeatherTransitions','weather_transitions',0x4c38f0,384,'B','unsigned8',
         '1ec99c8a43657376fa91b17d071cfc3529ff0ab6ab6f4672f41f79ce4bf562aa',{}),
        ('kWeatherSupportA','weather_support_a',0x4c3a70,12,'B','unsigned8',
         '219948cb30b001b5a042a14ce9b66aa568153650616badb6747bc65bc7dadbba',{}),
        ('kWeatherSupportB','weather_support_b',0x4c3a80,12,'B','unsigned8',
         '881298e2456a49b83f61c201fdf49ec6b09b5dbfa204814dc79f9ddb091a10f7',{}),
        ('kWeatherSupportC','weather_support_c',0x4c3a90,12,'B','unsigned8',
         '1abacf12ef7e448927e5ab50182d06f9f93ba4d6383ac4729ffcedb3a813e213',{}),
        ('kIndustryTargets','industry_targets',0x4d12e8,55,'I','unsigned32-le',
         'ea1792f6adbe96cd28a416b34eb61dbf8d6132df692f4a8f96ff77f731312d44',{}),
        ('kIndustryCoefficients','industry_coefficients',0x4c2908,4,'d','binary64-le',
         '6da3afb0356ff16cc6774cd4cbceac5b47b7599538f514e325e613db046d0799',{}),
        ('kRegionalFactors','regional_factors',0x4d13e8,4,'h','signed16-le',
         '0fbcefd41d94c83ff9689a6985e1803382071f81ac5f46def2e04c91ec55528f',{}),
        ('kRegionalCoefficients','regional_coefficients',0x4c28e8,4,'d','binary64-le',
         'd6d3d190e93bb6110a68f44cbbb0567415571ed481889e12635a294458d9771e',{}),
        ('kDemandTaxResponse','demand_tax_response',0x4d11b8,23,'h','signed16-le',
         '0a42171a4f828064dc8a386a22d3ce86c7810dd06109a42593c7913d6ae7df71',{}),
        ('kDemandIndustryFactors','demand_industry_factors',0x4d13c8,4,'d','binary64-le',
         '0a2695139ee159a62c65e790237e672faea6c7fc1b1fb57822762f98670d3f9c',{}),
        ('kDemandCoefficients','demand_coefficients',0x4c28c0,5,'d','binary64-le',
         'f6eaf4750f2929f783f2dddffb6a3f56e40953cae373525c78ea66d2996c9211',{}),
        ('kBuildingPollution','building_pollution',0x4d14b8,144,'B','unsigned8',
         '2a4be0498debbcb6b3d5fbe842c647bb21cbea10a05b76895b892627c762df04',{'first_id':112}),
        ('kBuildingDensity','building_density',0x4d1548,86,'B','unsigned8',
         '0c84d51e2f6325ff41f2722f71c64e9d688e6c80c96c9fa1835416e14bb073f1',{'first_id':112}),
        ('kLandValueStates','land_value_states',0x4cf390,144,'B','unsigned8',
         'f67a6328e6be30b4f23a6778e6036d1612323697afbab43fa78911104dddb4bd',{'first_id':112}),
        ('kZoneBuildingClasses', 'zone_building_classes', 0x4cf2e0, 86, 'h', 'signed16-le',
         '536e81ee027ea5acf525e7c8d9b42d80b314fc9cb6befbf0d42d6900b879f0b2', {'first_id': 112}),
        ('kZoneBuildingStates', 'zone_building_states', 0x4cf390, 86, 'B', 'unsigned8',
         '288bcf5c66055ccefdba5017bd4de6d73e7e42b1894562d1504fd4b0b00e5b59', {'first_id': 112}),
        ('kCensusScanWeights', 'census_scan_weights', 0x4cf438, 5, 'h', 'signed16-le',
         'f4d6080157d2239d280c31a62dcf89cc9b70f1e387d81e9561c9360d6a7c4487', {}),
    ]:
        byte_count = count * struct.calcsize('<' + code)
        raw = image.read_rva(va - image_base, byte_count)
        if len(raw) != byte_count or hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError('original ' + key + ' length/hash mismatch')
        decoded = struct.unpack('<' + str(count) + code, raw)
        cpp_type = {'h':'std::int16_t','i':'std::int32_t','B':'std::uint8_t','I':'std::uint32_t','d':'double'}[code]
        zone_headers.append('inline constexpr std::array<' + cpp_type + ', ' + str(count) + '> '
                            + symbol + ' = {' + ', '.join(str(value) for value in decoded) + '};\n')
        zone_metadata[key] = dict(va=f'{va:08X}', rva=f'{va - image_base:08X}',
                                 count=count, bytes=byte_count, type=kind, sha256=digest, **extra)

    entity_rules,entity_metadata=entity_sprite_rules(image)
    zone_headers.append('inline constexpr std::array<std::uint8_t,319> kEntitySpriteRules = {'+
                        ', '.join(str(v)for v in entity_rules)+'};\n')
    zone_metadata['entity_sprite_rules']=entity_metadata
    dirty_rules,dirty_metadata=entity_dirty_rules(image)
    zone_headers.append('inline constexpr std::array<std::uint8_t,85> kEntityDirtyRules = {'+
                        ', '.join(str(v)for v in dirty_rules)+'};\n')
    zone_metadata['entity_dirty_rules']=dirty_metadata
    tile_rules,tile_metadata=tile_dirty_rules(image)
    zone_headers.append('inline constexpr std::array<std::uint8_t,296> kTileDirtyRules = {'+
                        ', '.join(str(v)for v in tile_rules)+'};\n')
    zone_metadata['tile_dirty_rules']=tile_metadata
    terrain_rules,terrain_metadata=terrain_reconstruction_rules(image)
    zone_headers.append('inline constexpr std::array<std::uint8_t,296> kTerrainReconstructionRules = {'+
                        ', '.join(str(v)for v in terrain_rules)+'};\n')
    zone_metadata['terrain_reconstruction_rules']=terrain_metadata
    neighbour_resources,neighbour_metadata=neighbour_name_resources(image)
    zone_headers.append('inline constexpr std::array<std::uint8_t,28843> kNeighbourNameResources = {'+
                        ', '.join(str(v)for v in neighbour_resources)+'};\n')
    zone_metadata['neighbour_name_resources']=neighbour_metadata
    notice_header='inline constexpr std::optional<std::array<std::int16_t,80>> kNoticePriorities = '
    notice_header+=('std::nullopt;\n' if notices is None else
                   'std::array<std::int16_t,80>{'+', '.join(str(v) for v in notices)+'};\n')
    notice_header+='inline constexpr std::optional<std::array<std::uint16_t,80>> kNoticeDecayRates = '
    notice_header+=('std::nullopt;\n' if decays is None else
                   'std::array<std::uint16_t,80>{'+', '.join(str(v) for v in decays)+'};\n')
    header_text = ('// Generated from caller-supplied original data. Do not commit.\n'
                   '#pragma once\n#include <array>\n#include <cstdint>\n#include <optional>\n'
                   'namespace sc2k::sim::generated {\n'
                   'inline constexpr std::array<std::int32_t, 16> kGraphMinima = {'
                   + ', '.join(str(value) for value in values) + '};\n'
                   'inline constexpr std::array<std::uint32_t, 18> kAvailabilityMasks = {'
                   + ', '.join(str(value) for value in masks) + '};\n'
                   'inline constexpr std::array<std::int16_t, 144> kBuildingSizes = {'
                   + ', '.join(str(value) for value in sizes) + '};\n'
                   'inline constexpr std::array<std::uint16_t, 16> kCornerMarkers = {'
                   + ', '.join(str(value) for value in corners) + '};\n'
                   + ''.join(zone_headers) + notice_header + '}\n')
    provenance = {'exe_sha256': EXE_HASH, 'image_base': f'{image_base:08X}',
                  'tables': {'graph_minima': {'va': '004CF180', 'rva': '000CF180',
                      'count': 16, 'bytes': 64, 'type': 'signed32-le', 'sha256': MINIMA_HASH},
                      'availability_masks': {'va': '004D13F0', 'rva': '000D13F0',
                      'count': 18, 'bytes': 72, 'type': 'unsigned32-le', 'sha256': AVAILABILITY_HASH},
                      'building_sizes': {'va': '004D0548', 'rva': '000D0548',
                      'count': 144, 'bytes': 288, 'type': 'signed16-le',
                      'first_id': 112, 'sha256': BUILDING_SIZE_HASH},
                      'corner_markers': {'va': '004C3F08', 'rva': '000C3F08',
                      'count': 16, 'bytes': 32, 'type': 'unsigned16-le',
                      'rotations': 4, 'corners_per_rotation': 4, 'sha256': CORNER_HASH}}}
    provenance['tables'].update(zone_metadata)
    provenance['notice_priorities_available']=notices is not None
    provenance['notice_decay_rates_available']=decays is not None
    if decays is not None:provenance['tables']['notice_decay_rates']=decay_metadata
    if notices is not None:
        provenance['data_assets']={'DATA_USA.IDX':INDEX_HASH,'DATA_USA.DAT':DATA_HASH}
        provenance['tables']['notice_priorities']=notice_metadata
    manifest_text = json.dumps(provenance, indent=2) + '\n'
    # Validate both payloads and all identities before touching previous outputs.
    # Publish only complete files; build availability follows successful generation,
    # not the mere existence of either file after an interrupted build.
    out_dir.mkdir(parents=True, exist_ok=True)
    pending = []
    try:
        for target, text in ((header, header_text), (manifest, manifest_text)):
            with tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', newline='\n',
                    dir=out_dir, prefix='simulation-tables-', suffix='.tmp', delete=False) as stream:
                temporary = Path(stream.name)
                pending.append((temporary, target))
                stream.write(text)
        for temporary, target in pending:
            temporary.replace(target)
    finally:
        for temporary, _ in pending:
            temporary.unlink(missing_ok=True)
    return header, manifest


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out-dir', type=Path, required=True)
    args = parser.parse_args()
    generate(args.exe, args.out_dir)
    print('Generated original simulation tables and provenance (no table values committed)')
