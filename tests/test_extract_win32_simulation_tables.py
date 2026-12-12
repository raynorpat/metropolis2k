"""Original-table identity, provenance and source/output protection."""
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct

import pytest
import extract_win32_simulation_tables as x

ROOT = Path(__file__).resolve().parents[1]
DEMO = ROOT / 'work/win95/simdemo.exe'
EXE_HASH = '4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0'
MINIMA_HASH = 'b70d74b475bd9c0dc4573a04882b87b9841111d8348694413263cdccef4ded06'


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_neighbour_name_resources(tmp_path):
    out=tmp_path/'generated_simulation';x.generate(DEMO,out)
    header=(out/'SimulationTables.generated.h').read_text()
    match=re.search(r'kNeighbourNameResources\s*=\s*\{([^}]+)\}',header)
    assert match is not None
    raw=bytes(int(v.strip())for v in match.group(1).split(','))
    assert len(raw)==28843
    assert hashlib.sha256(raw).hexdigest()=='3f7594b02ff4f8e7ff9adbc4370638d241c6e151435d085fb88ffd3355d890b6'
    metadata=json.loads((out/'manifest.json').read_text())['tables']['neighbour_name_resources']
    assert metadata['count']==1048 and metadata['bytes']==28843
    assert metadata['code_page']==1252 and metadata['language']==1033
    assert metadata['source_sha256']=='543d411da49adaf3962adecb94137ae59faec1a641d627c32fc2a3b31278ab4a'


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_notice_priorities(tmp_path):
    out=tmp_path/'generated_simulation';x.generate(DEMO,out)
    header=(out/'SimulationTables.generated.h').read_text()
    match=re.search(r'kNoticePriorities\s*=\s*std::array<std::int16_t,80>\{([^}]+)\}',header)
    assert match is not None
    values=[int(v.strip()) for v in match.group(1).split(',')]
    raw=struct.pack('<80h',*values)
    digest='74f8a0b1ef4a40b0ac154ac204bda126fd3bd6b527118f6518d62d9c470b435f'
    assert hashlib.sha256(raw).hexdigest()==digest
    table=json.loads((out/'manifest.json').read_text())['tables']['notice_priorities']
    assert table==dict(resource_id=1004,offset=160227,count=80,bytes=160,type='signed16-be-to-le',
        source_sha256='7b10d8d2b15119b094801f36f78111301ea1bd129fe3f0d77d4a54e8b5046ad1',sha256=digest)


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_notice_decay_rates(tmp_path):
    out=tmp_path/'generated_simulation';x.generate(DEMO,out)
    header=(out/'SimulationTables.generated.h').read_text()
    match=re.search(r'kNoticeDecayRates\s*=\s*std::array<std::uint16_t,80>\{([^}]+)\}',header)
    assert match is not None
    values=[int(v.strip()) for v in match.group(1).split(',')]
    digest='716769a5bfe9cfd25a1b9628e347aa9f53c7d5c3e961cd966b42b29db087872b'
    assert hashlib.sha256(struct.pack('<80H',*values)).hexdigest()==digest
    table=json.loads((out/'manifest.json').read_text())['tables']['notice_decay_rates']
    assert table==dict(resource_id=1005,offset=160387,count=80,bytes=160,type='unsigned16-be-to-le',
        source_sha256='442d87b6de11bfd49c6f85a4279e958c70dec088e7a5a99b3643ae221b41d12f',sha256=digest)


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_executable_only_has_no_notice_priorities(tmp_path):
    source=tmp_path/'simdemo.exe';shutil.copyfile(DEMO,source)
    out=tmp_path/'generated_simulation';x.generate(source,out)
    assert 'kNoticePriorities = std::nullopt' in (out/'SimulationTables.generated.h').read_text()
    assert 'kNoticeDecayRates = std::nullopt' in (out/'SimulationTables.generated.h').read_text()
    assert 'notice_priorities' not in json.loads((out/'manifest.json').read_text())['tables']


@pytest.mark.parametrize('mode',['partial_index','partial_data','changed_index','changed_data'])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_rejected_notice_assets_preserve_outputs(tmp_path,mode):
    source=tmp_path/'simdemo.exe';shutil.copyfile(DEMO,source)
    for filename in ('DATA_USA.IDX','DATA_USA.DAT'):
        if mode=='partial_index' and filename.endswith('DAT'):continue
        if mode=='partial_data' and filename.endswith('IDX'):continue
        shutil.copyfile(DEMO.parent/filename,tmp_path/filename)
    if mode=='changed_index':(tmp_path/'DATA_USA.IDX').write_bytes(b'changed index')
    if mode=='changed_data':(tmp_path/'DATA_USA.DAT').write_bytes(b'changed data')
    out=tmp_path/'generated_simulation';out.mkdir()
    (out/'SimulationTables.generated.h').write_text('previous header')
    (out/'manifest.json').write_text('previous manifest')
    with pytest.raises(ValueError,match='DATA_USA'):x.generate(source,out)
    assert (out/'SimulationTables.generated.h').read_text()=='previous header'
    assert (out/'manifest.json').read_text()=='previous manifest'


@pytest.mark.parametrize('symbol,key,va,count,code,kind,digest', [
    ('kEntityCreationNeighbours','entity_creation_neighbours',0x4d0108,24,'h','signed16-le',
     'e9e5be38ffd74ba584ca4944edb6e3807c45b48f74b1b963c71ebd45c8c5b234'),
    ('kEntityRouteRules','entity_route_rules',0x4d01a0,24,'B','unsigned8',
     'f0142f1edc3ef461422230fc942734aada3b3d88047bb5c750bf7d325370c729'),
    ('kSpecialPierDirections','special_pier_directions',0x4cf448,8,'h','signed16-le',
     '5234fbdc44443e2b1dcc0bac157a22c24e4fe5133671a73ea7ff972792fab400'),
    ('kBuildingMetadataKinds','building_metadata_kinds',0x4cfbf0,58,'B','unsigned8',
     '012ae7c62bf124c17357bef2f51efbe456cfca43e85c21549bd39505d0279689'),
    ('kGrowthBuildingRules','growth_building_rules',0x4cf3e6,82,'B','unsigned8',
     'bb738b0588821ba9a5f6de019b2379cc988da35bd9355d742954c12be0be9a1a'),
    ('kGrowthTransportRules','growth_transport_rules',0x4d03f0,48,'B','unsigned8',
     'af077a90958abfe0b38c083856fb700c54ce1f1cc5c24af0e5d9d8a339134921'),
    ('kSettlementFactors','settlement_factors',0x4d1d40,16,'h','signed16-le',
     'f47d9a0f37bdd53421813ecbcd34eaca716d5035e6ba85e732e8ae9ae60f9da1'),
    ('kPlantPricePrefix','plant_price_prefix',0x4c3c08,11,'i','signed32-le',
     'fc7b240269a2696854ec9ef36e96e842fcf175ba9e1319d6f64c957aef6b8117'),
    ('kPlantRenewalIndices','plant_renewal_indices',0x4cfe46,7,'h','signed16-le',
     '8df86aa7ae4473fd9bf7ed7d74b258ddb4cd0ef1c27c5361429d6064fcd2d9e0'),
    ('kEventDivisors','event_divisors',0x4d1798,4,'h','signed16-le',
     '82c720521d3e5e7968ccf6c84f680c4ab76d71b76ff580c8095d46ef0bde92db'),
    ('kCityAdvisoryResources','city_advisory_resources',0x4d1748,15,'I','unsigned32-le',
     'c44302cd0c819ead94ddcd41bce7089e213ce7c3717b019b4a7577ce58e6b571'),
    ('kSevereWeatherResources','severe_weather_resources',0x4d1788,3,'I','unsigned32-le',
     '59ec27d7a89005d771233072b1b1083cb126f3659bb7765634c417049ccdcf69'),
    ('kMilestoneThresholds','milestone_thresholds',0x4ce8d4,11,'I','unsigned32-le',
     '065da9b561af6461f8104bd6a8b18e9b56c073ac72c48884904bf2548d5801e8'),
    ('kWeatherTransitions','weather_transitions',0x4c38f0,384,'B','unsigned8',
     '1ec99c8a43657376fa91b17d071cfc3529ff0ab6ab6f4672f41f79ce4bf562aa'),
    ('kWeatherSupportA','weather_support_a',0x4c3a70,12,'B','unsigned8',
     '219948cb30b001b5a042a14ce9b66aa568153650616badb6747bc65bc7dadbba'),
    ('kWeatherSupportB','weather_support_b',0x4c3a80,12,'B','unsigned8',
     '881298e2456a49b83f61c201fdf49ec6b09b5dbfa204814dc79f9ddb091a10f7'),
    ('kWeatherSupportC','weather_support_c',0x4c3a90,12,'B','unsigned8',
     '1abacf12ef7e448927e5ab50182d06f9f93ba4d6383ac4729ffcedb3a813e213'),
    ('kIndustryTargets','industry_targets',0x4d12e8,55,'I','unsigned32-le',
     'ea1792f6adbe96cd28a416b34eb61dbf8d6132df692f4a8f96ff77f731312d44'),
    ('kIndustryCoefficients','industry_coefficients',0x4c2908,4,'d','binary64-le',
     '6da3afb0356ff16cc6774cd4cbceac5b47b7599538f514e325e613db046d0799'),
    ('kDemandTaxResponse','demand_tax_response',0x4d11b8,23,'h','signed16-le',
     '0a42171a4f828064dc8a386a22d3ce86c7810dd06109a42593c7913d6ae7df71'),
    ('kDemandIndustryFactors','demand_industry_factors',0x4d13c8,4,'d','binary64-le',
     '0a2695139ee159a62c65e790237e672faea6c7fc1b1fb57822762f98670d3f9c'),
    ('kDemandCoefficients','demand_coefficients',0x4c28c0,5,'d','binary64-le',
     'f6eaf4750f2929f783f2dddffb6a3f56e40953cae373525c78ea66d2996c9211'),
    ('kRegionalFactors','regional_factors',0x4d13e8,4,'h','signed16-le',
     '0fbcefd41d94c83ff9689a6985e1803382071f81ac5f46def2e04c91ec55528f'),
    ('kRegionalCoefficients','regional_coefficients',0x4c28e8,4,'d','binary64-le',
     'd6d3d190e93bb6110a68f44cbbb0567415571ed481889e12635a294458d9771e'),
])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_demand_tables(tmp_path,symbol,key,va,count,code,kind,digest):
    out=tmp_path/'generated_simulation'
    x.generate(DEMO,out)
    header=(out/'SimulationTables.generated.h').read_text(encoding='utf-8')
    match=re.search(symbol+r'\s*=\s*\{([^}]+)\}',header)
    assert match is not None
    decode=float if code=='d' else int
    values=[decode(v.strip()) for v in match.group(1).split(',')]
    raw=struct.pack('<'+str(count)+code,*values)
    assert len(values)==count and hashlib.sha256(raw).hexdigest()==digest
    manifest=json.loads((out/'manifest.json').read_text(encoding='utf-8'))
    assert manifest['tables'][key]==dict(va=f'{va:08X}',rva=f'{va-0x400000:08X}',
        count=count,bytes=len(raw),type=kind,sha256=digest)


@pytest.mark.parametrize('symbol,key,va,count,digest', [
    ('kBuildingPollution','building_pollution',0x4d14b8,144,
     '2a4be0498debbcb6b3d5fbe842c647bb21cbea10a05b76895b892627c762df04'),
    ('kBuildingDensity','building_density',0x4d1548,86,
     '0c84d51e2f6325ff41f2722f71c64e9d688e6c80c96c9fa1835416e14bb073f1'),
    ('kLandValueStates','land_value_states',0x4cf390,144,
     'f67a6328e6be30b4f23a6778e6036d1612323697afbab43fa78911104dddb4bd'),
])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_statistics_tables(tmp_path,symbol,key,va,count,digest):
    out=tmp_path/'generated_simulation'
    x.generate(DEMO,out)
    header=(out/'SimulationTables.generated.h').read_text(encoding='utf-8')
    match=re.search(symbol+r'\s*=\s*\{([^}]+)\}',header)
    assert match is not None
    values=bytes(int(v.strip()) for v in match.group(1).split(','))
    assert len(values)==count and hashlib.sha256(values).hexdigest()==digest
    manifest=json.loads((out/'manifest.json').read_text(encoding='utf-8'))
    assert manifest['tables'][key]==dict(va=f'{va:08X}',rva=f'{va-0x400000:08X}',
        count=count,bytes=count,type='unsigned8',sha256=digest,first_id=112)


def test_rejected_image_preserves_existing_outputs(tmp_path):
    source = tmp_path / 'simdemo.exe'
    source.write_bytes(b'unsupported image')
    out = tmp_path / 'generated_simulation'
    out.mkdir()
    header = out / 'SimulationTables.generated.h'
    manifest = out / 'manifest.json'
    header.write_text('previous header', encoding='utf-8')
    manifest.write_text('previous manifest', encoding='utf-8')
    with pytest.raises(ValueError, match='SHA-256'):
        x.generate(source, out)
    assert header.read_text(encoding='utf-8') == 'previous header'
    assert manifest.read_text(encoding='utf-8') == 'previous manifest'
    assert source.read_bytes() == b'unsupported image'


@pytest.mark.parametrize('rva,key',[(0xcf448,'special_pier_directions'),(0xcfbf0,'building_metadata_kinds'),
    (0xd0108,'entity_creation_neighbours'),(0xd01a0,'entity_route_rules')])
@pytest.mark.parametrize('failure',['changed','truncated'])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_rejected_special_zone_rules_preserve_outputs(tmp_path,monkeypatch,rva,key,failure):
    reader=x.PEImage
    class BrokenRead(reader):
        def read_rva(self,requested,size):
            raw=super().read_rva(requested,size)
            if requested==rva:return bytes([raw[0]^1])+raw[1:] if failure=='changed' else raw[:-1]
            return raw
    monkeypatch.setattr(x,'PEImage',BrokenRead)
    out=tmp_path/'generated_simulation';out.mkdir()
    header,manifest=out/'SimulationTables.generated.h',out/'manifest.json'
    header.write_text('previous header');manifest.write_text('previous manifest')
    with pytest.raises(ValueError,match=key):x.generate(DEMO,out)
    assert header.read_text()=='previous header' and manifest.read_text()=='previous manifest'


def test_requires_ignored_output_directory(tmp_path):
    with pytest.raises(ValueError, match='generated_simulation'):
        x.generate(tmp_path / 'unused.exe', tmp_path / 'source')
    assert not (tmp_path / 'source').exists()


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_graph_minima_and_provenance(tmp_path):
    out = tmp_path / 'generated_simulation'
    x.generate(DEMO, out)
    header = (out / 'SimulationTables.generated.h').read_text(encoding='utf-8')
    match = re.search(r'kGraphMinima\s*=\s*\{([^}]+)\}', header)
    assert match is not None
    values = [int(value.strip()) for value in match.group(1).split(',')]
    assert len(values) == 16
    assert hashlib.sha256(struct.pack('<16i', *values)).hexdigest() == MINIMA_HASH
    manifest = json.loads((out / 'manifest.json').read_text(encoding='utf-8'))
    assert manifest['exe_sha256'] == EXE_HASH
    assert manifest['image_base'] == '00400000'
    table = manifest['tables']['graph_minima']
    assert table == {'va': '004CF180', 'rva': '000CF180', 'count': 16,
                     'bytes': 64, 'type': 'signed32-le', 'sha256': MINIMA_HASH}


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_never_overwrites_supplied_image(tmp_path):
    out = tmp_path / 'generated_simulation'
    out.mkdir()
    source = out / 'SimulationTables.generated.h'
    source.write_bytes(DEMO.read_bytes())
    with pytest.raises(ValueError, match='overwrite'):
        x.generate(source, out)
    assert hashlib.sha256(source.read_bytes()).hexdigest() == EXE_HASH


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_availability_masks_and_provenance(tmp_path):
    out = tmp_path / 'generated_simulation'
    x.generate(DEMO, out)
    header = (out / 'SimulationTables.generated.h').read_text(encoding='utf-8')
    match = re.search(r'kAvailabilityMasks\s*=\s*\{([^}]+)\}', header)
    assert match is not None
    values = [int(value.strip()) for value in match.group(1).split(',')]
    expected = '6fffc1a840c587e3e5222307ff97878bcf8de18f0a3ba589bf3f95640c96bb49'
    assert len(values) == 18
    assert hashlib.sha256(struct.pack('<18I', *values)).hexdigest() == expected
    manifest = json.loads((out / 'manifest.json').read_text(encoding='utf-8'))
    assert manifest['tables']['availability_masks'] == {
        'va': '004D13F0', 'rva': '000D13F0', 'count': 18, 'bytes': 72,
        'type': 'unsigned32-le', 'sha256': expected}


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_building_sizes_and_provenance(tmp_path):
    out = tmp_path / 'generated_simulation'
    x.generate(DEMO, out)
    header = (out / 'SimulationTables.generated.h').read_text(encoding='utf-8')
    match = re.search(r'kBuildingSizes\s*=\s*\{([^}]+)\}', header)
    assert match is not None
    values = [int(value.strip()) for value in match.group(1).split(',')]
    expected = '2121b2e0b7a982f645d92ced57479da17ee69324317f7e6b18ba02c152545018'
    assert len(values) == 144
    assert hashlib.sha256(struct.pack('<144h', *values)).hexdigest() == expected
    manifest = json.loads((out / 'manifest.json').read_text(encoding='utf-8'))
    assert manifest['tables']['building_sizes'] == {
        'va': '004D0548', 'rva': '000D0548', 'count': 144, 'bytes': 288,
        'type': 'signed16-le', 'first_id': 112, 'sha256': expected}


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_corner_markers_and_provenance(tmp_path):
    out = tmp_path / 'generated_simulation'
    x.generate(DEMO, out)
    header = (out / 'SimulationTables.generated.h').read_text(encoding='utf-8')
    match = re.search(r'kCornerMarkers\s*=\s*\{([^}]+)\}', header)
    assert match is not None
    values = [int(value.strip()) for value in match.group(1).split(',')]
    expected = 'f8047e76ddbd5451d68d989b720bcccf95e8acee15962db4a783f7fa06620203'
    assert len(values) == 16
    assert hashlib.sha256(struct.pack('<16H', *values)).hexdigest() == expected
    manifest = json.loads((out / 'manifest.json').read_text(encoding='utf-8'))
    assert manifest['tables']['corner_markers'] == {
        'va': '004C3F08', 'rva': '000C3F08', 'count': 16, 'bytes': 32,
        'type': 'unsigned16-le', 'rotations': 4, 'corners_per_rotation': 4,
        'sha256': expected}


@pytest.mark.parametrize('symbol,key,va,rva,count,code,kind,digest,extra', [
    ('kZoneBuildingClasses', 'zone_building_classes', '004CF2E0', '000CF2E0', 86, 'h', 'signed16-le',
     '536e81ee027ea5acf525e7c8d9b42d80b314fc9cb6befbf0d42d6900b879f0b2', {'first_id': 112}),
    ('kZoneBuildingStates', 'zone_building_states', '004CF390', '000CF390', 86, 'B', 'unsigned8',
     '288bcf5c66055ccefdba5017bd4de6d73e7e42b1894562d1504fd4b0b00e5b59', {'first_id': 112}),
    ('kCensusScanWeights', 'census_scan_weights', '004CF438', '000CF438', 5, 'h', 'signed16-le',
     'f4d6080157d2239d280c31a62dcf89cc9b70f1e387d81e9561c9360d6a7c4487', {}),
])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_zone_building_tables(tmp_path, symbol, key, va, rva, count, code, kind, digest, extra):
    out = tmp_path / 'generated_simulation'
    x.generate(DEMO, out)
    header = (out / 'SimulationTables.generated.h').read_text(encoding='utf-8')
    match = re.search(symbol + r'\s*=\s*\{([^}]+)\}', header)
    assert match is not None
    values = [int(value.strip()) for value in match.group(1).split(',')]
    payload = struct.pack('<' + str(count) + code, *values)
    assert len(values) == count and hashlib.sha256(payload).hexdigest() == digest
    manifest = json.loads((out / 'manifest.json').read_text(encoding='utf-8'))
    assert manifest['tables'][key] == dict(va=va, rva=rva, count=count, bytes=len(payload),
                                         type=kind, sha256=digest, **extra)


@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_entity_sprite_rules(tmp_path):
    out=tmp_path/'generated_simulation';x.generate(DEMO,out)
    header=(out/'SimulationTables.generated.h').read_text(encoding='utf-8')
    match=re.search(r'kEntitySpriteRules\s*=\s*\{([^}]+)\}',header)
    assert match is not None
    raw=bytes(int(v.strip()) for v in match.group(1).split(','))
    digest='1c4b61d72db1dc7812493479908e711bd8bad8813fe664bb442212c76245e870'
    assert len(raw)==319 and hashlib.sha256(raw).hexdigest()==digest
    sources=[(0x4cff10,34),(0x4cff38,34),(0x4cffa8,8),(0x4cffb0,32),
        (0x4cffd0,4),(0x4cffd8,16),(0x4cffe8,3),(0x4cffec,3),(0x4cfff0,25),
        (0x4d0010,8),(0x4d0018,24),(0x4d0030,24),(0x4d0048,24),(0x4d0060,48)]+[(0x4d00e8+i*4,4)for i in range(8)]
    image=x.PEImage(DEMO.read_bytes());parts=[image.read_rva(va-0x400000,count)for va,count in sources]
    assert raw==b''.join(parts)
    metadata=json.loads((out/'manifest.json').read_text())['tables']['entity_sprite_rules']
    assert metadata['count']==319 and metadata['bytes']==319 and metadata['type']=='segmented-rule-bytes' and metadata['sha256']==digest
    assert [(int(part['va'],16),part['bytes'])for part in metadata['segments']]==sources
    assert [part['sha256']for part in metadata['segments']]==[hashlib.sha256(part).hexdigest()for part in parts]


@pytest.mark.parametrize('failure',['changed','truncated'])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_rejected_entity_rules_preserve_outputs(tmp_path,monkeypatch,failure):
    reader=x.PEImage
    class BrokenRead(reader):
        def read_rva(self,rva,size):
            raw=super().read_rva(rva,size)
            if rva==0xcff10:
                return bytes([raw[0]^1])+raw[1:] if failure=='changed' else raw[:-1]
            return raw
    monkeypatch.setattr(x,'PEImage',BrokenRead)
    out=tmp_path/'generated_simulation';out.mkdir()
    header,manifest=out/'SimulationTables.generated.h',out/'manifest.json'
    header.write_text('previous header');manifest.write_text('previous manifest')
    with pytest.raises(ValueError,match='entity sprite'):x.generate(DEMO,out)
    assert header.read_text()=='previous header' and manifest.read_text()=='previous manifest'

@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_entity_dirty_rules(tmp_path):
    out=tmp_path/'generated_simulation';x.generate(DEMO,out)
    header=(out/'SimulationTables.generated.h').read_text(encoding='utf-8')
    match=re.search(r'kEntityDirtyRules\s*=\s*\{([^}]+)\}',header)
    assert match is not None
    raw=bytes(int(v.strip())for v in match.group(1).split(','))
    sources=[(0x4cff38,34),(0x4d00a0,17),(0x4d00b8,17),(0x4d00d0,17)]
    image=x.PEImage(DEMO.read_bytes());parts=[image.read_rva(va-0x400000,count)for va,count in sources]
    digest='f154436e53e33a43f5548430e82082aca026dc7900e507733cf7443f1747d8f4'
    assert raw==b''.join(parts) and len(raw)==85 and hashlib.sha256(raw).hexdigest()==digest
    metadata=json.loads((out/'manifest.json').read_text())['tables']['entity_dirty_rules']
    assert metadata['count']==85 and metadata['bytes']==85 and metadata['sha256']==digest
    assert [(int(s['va'],16),s['bytes'])for s in metadata['segments']]==sources
    assert [s['sha256']for s in metadata['segments']]==[hashlib.sha256(p).hexdigest()for p in parts]


@pytest.mark.parametrize('failure',['changed','truncated'])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_rejected_entity_dirty_rules_preserve_outputs(tmp_path,monkeypatch,failure):
    reader=x.PEImage
    class BrokenRead(reader):
        def read_rva(self,rva,size):
            raw=super().read_rva(rva,size)
            if rva==0xd00a0:
                return bytes([raw[0]^1])+raw[1:] if failure=='changed' else raw[:-1]
            return raw
    monkeypatch.setattr(x,'PEImage',BrokenRead)
    out=tmp_path/'generated_simulation';out.mkdir()
    header,manifest=out/'SimulationTables.generated.h',out/'manifest.json'
    header.write_text('previous header');manifest.write_text('previous manifest')
    with pytest.raises(ValueError,match='entity dirty'):x.generate(DEMO,out)
    assert header.read_text()=='previous header' and manifest.read_text()=='previous manifest'

@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_tile_dirty_rules(tmp_path):
    out=tmp_path/'generated_simulation';x.generate(DEMO,out)
    match=re.search(r'kTileDirtyRules\s*=\s*\{([^}]+)\}',(out/'SimulationTables.generated.h').read_text(encoding='utf-8'))
    assert match is not None
    raw=bytes(int(v.strip())for v in match.group(1).split(','));sources=[(0x4cf4b0,144),(0x4cf540,144),(0x4c3f00,8)]
    image=x.PEImage(DEMO.read_bytes());parts=[image.read_rva(va-0x400000,count)for va,count in sources]
    digest='6157950a9a1c592ae308053477953962827936e0a4ab31aa5b35a63a5a7074ed'
    assert raw==b''.join(parts) and len(raw)==296 and hashlib.sha256(raw).hexdigest()==digest
    metadata=json.loads((out/'manifest.json').read_text())['tables']['tile_dirty_rules']
    assert metadata['count']==296 and metadata['bytes']==296 and metadata['sha256']==digest
    assert [(int(s['va'],16),s['bytes'])for s in metadata['segments']]==sources
    assert [s['sha256']for s in metadata['segments']]==[hashlib.sha256(p).hexdigest()for p in parts]


@pytest.mark.parametrize('failure',['changed','truncated'])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_rejected_tile_dirty_rules_preserve_outputs(tmp_path,monkeypatch,failure):
    reader=x.PEImage
    class BrokenRead(reader):
        def read_rva(self,rva,size):
            raw=super().read_rva(rva,size)
            if rva==0xcf4b0:
                return bytes([raw[0]^1])+raw[1:] if failure=='changed' else raw[:-1]
            return raw
    monkeypatch.setattr(x,'PEImage',BrokenRead)
    out=tmp_path/'generated_simulation';out.mkdir()
    header,manifest=out/'SimulationTables.generated.h',out/'manifest.json'
    header.write_text('previous header');manifest.write_text('previous manifest')
    with pytest.raises(ValueError,match='tile dirty'):x.generate(DEMO,out)
    assert header.read_text()=='previous header' and manifest.read_text()=='previous manifest'

@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_native_terrain_reconstruction_rules(tmp_path):
    out=tmp_path/'generated_simulation';x.generate(DEMO,out)
    match=re.search(r'kTerrainReconstructionRules\s*=\s*\{([^}]+)\}',(out/'SimulationTables.generated.h').read_text(encoding='utf-8'))
    assert match is not None
    raw=bytes(int(v.strip())for v in match.group(1).split(','));sources=[(0x4cf8f8,16),(0x4cf910,16),(0x4cf950,8),(0x4cf7e8,256)]
    image=x.PEImage(DEMO.read_bytes());parts=[image.read_rva(va-0x400000,count)for va,count in sources]
    digest='78662b2f7e8cb49548c4532c1717366012a8f68edd01cd836e7fe693cfd54b69'
    assert raw==b''.join(parts) and len(raw)==296 and hashlib.sha256(raw).hexdigest()==digest
    metadata=json.loads((out/'manifest.json').read_text())['tables']['terrain_reconstruction_rules']
    assert metadata['count']==296 and metadata['bytes']==296 and metadata['sha256']==digest
    assert [(int(s['va'],16),s['bytes'])for s in metadata['segments']]==sources
    assert [s['sha256']for s in metadata['segments']]==[hashlib.sha256(p).hexdigest()for p in parts]


@pytest.mark.parametrize('failure',['changed','truncated'])
@pytest.mark.skipif(not DEMO.exists(), reason='caller-supplied original absent')
def test_rejected_terrain_reconstruction_rules_preserve_outputs(tmp_path,monkeypatch,failure):
    reader=x.PEImage
    class BrokenRead(reader):
        def read_rva(self,rva,size):
            raw=super().read_rva(rva,size)
            if rva==0xcf7e8:
                return bytes([raw[0]^1])+raw[1:] if failure=='changed' else raw[:-1]
            return raw
    monkeypatch.setattr(x,'PEImage',BrokenRead)
    out=tmp_path/'generated_simulation';out.mkdir()
    header,manifest=out/'SimulationTables.generated.h',out/'manifest.json'
    header.write_text('previous header');manifest.write_text('previous manifest')
    with pytest.raises(ValueError,match='terrain reconstruction'):x.generate(DEMO,out)
    assert header.read_text()=='previous header' and manifest.read_text()=='previous manifest'
