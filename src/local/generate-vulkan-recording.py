#!/usr/bin/env python3
"""Generate conservative Vulkan thunks from this checkout's registry and dispatcher.

Every populated dispatcher slot is wrapped, including unsupported commands. Only
value arguments, known flat arrays and explicitly deep-copied structures may be
deferred. Everything else drains the producer before calling the original API.
Platform guards are copied from the actual Vulkan-Hpp dispatcher declaration.
"""
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET


def generate(registry, header):
    root = ET.parse(registry).getroot()
    types = {e.get('name') or e.findtext('name'): e for e in root.findall('./types/type')}
    commands = {e.get('name') or e.findtext('proto/name'): e for e in root.findall('./commands/command')}
    custom = {'VkWriteDescriptorSet', 'VkDependencyInfo', 'VkRenderingInfo'}
    def vulkan(element):
        return 'vulkan' in element.get('api', 'vulkan').split(',')

    def decl(element):
        # Registry comments are prose, not part of a C prototype.
        return ''.join(element.itertext()).split('//')[0].strip()

    def flat(name, seen=()):
        if name in seen: return False
        t = types.get(name)
        if t is None: return name != 'void'
        if t.get('alias'): return flat(t.get('alias'), (*seen, name))
        if t.get('category') not in ('struct', 'union'): return True
        return all('*' not in decl(m) and flat(m.findtext('type'), (*seen, name))
                   for m in t.findall('member') if vulkan(m))

    def copyable(name):
        t = types.get(name)
        if name in custom or flat(name): return True
        if t is None: return False
        if t.get('alias'): return copyable(t.get('alias'))
        members = [m for m in t.findall('member') if vulkan(m)]
        return (t.get('category') == 'struct' and
                any(m.findtext('name') == 'pNext' for m in members) and
                all(m.findtext('name') == 'pNext' or
                    ('*' not in decl(m) and flat(m.findtext('type'))) for m in members))

    # Descriptor writes and view destruction are ordered after the commands recorded so far.
    ORDERED_HOST_CALLS = {'vkUpdateDescriptorSets', 'vkDestroyImageView'}
    # These touch no command pool and do not depend on unreplayed commands.  A timeline
    # wait is safe because every submit is published to the worker at once (a tick
    # still being recorded could never have been waited for in the direct design).
    NO_DRAIN_CALLS = {'vkGetSemaphoreCounterValue', 'vkGetSemaphoreCounterValueKHR',
                      'vkWaitSemaphores', 'vkWaitSemaphoresKHR', 'vkCreateImageView',
                      'vkGetBufferDeviceAddress', 'vkGetBufferDeviceAddressKHR',
                      # Native XPR records allocate while the worker may still write
                      # other sets of the same pool (vkUpdateDescriptorSets needs only
                      # the destination set synchronized).
                      'vkAllocateDescriptorSets',
                      # Likewise a free: a set is freed only once the GPU passed the tick
                      # it retired at, so no unreplayed packet names it (once a frame).
                      'vkFreeDescriptorSets',
                      # New objects no queued packet can reference.
                      'vkCreateDescriptorSetLayout', 'vkCreateSampler',
                      # (congelado-11-30) Memory calls VMA makes while holding its own locks (the block vector's
                      # m_Mutex in Allocate/CreateBlock/Free, a block's m_MapAndBindMutex in Map/Bind): a drain there
                      # waited for the worker while the worker, replaying the upscale (SmokeApply's images at the new
                      # render size), waited for the same VMA lock - deadlock, log 20261130-082148-779 (Kyty.Gpu in
                      # VmaBlockVector::CreateBlock -> vkAllocateMemory -> Drain; Kyty.Record in VmaBlockVector::Allocate).
                      # They touch no command pool, no queued packet can name the new memory, and VMA already
                      # serializes map/bind per VkDeviceMemory.
                      # (congelado-2, log 20261130-095637-842) vkFreeMemory too: VMA destroys the image or buffer
                      # with the driver's own vkDestroyImage / vkDestroyBuffer (not these thunks, no drain) and then
                      # frees its memory here, under its locks or the emulator's (the image pool's): a drain there
                      # waited for the worker while the worker waited for that lock. No packet can name memory whose
                      # resources are already destroyed.
                      'vkFreeMemory', 'vkAllocateMemory', 'vkMapMemory', 'vkMapMemory2', 'vkMapMemory2KHR', 'vkUnmapMemory',
                      'vkUnmapMemory2', 'vkUnmapMemory2KHR', 'vkBindImageMemory', 'vkBindImageMemory2',
                      'vkBindImageMemory2KHR', 'vkBindBufferMemory', 'vkBindBufferMemory2', 'vkBindBufferMemory2KHR',
                      # (drenar-directas) Log 20261208-231332-495 (8316407): [grabador-lento] "el hilo de render espero
                      # 4-18 ms a vaciar Kyty.Record" desde Wrapped_vkGetPhysicalDeviceSparseImageFormatProperties (11 = 94 ms)
                      # y vkGetPhysicalDeviceImageFormatProperties (CreateSparseImage / Image::Image <- InsertImage <-
                      # TexAnticipadaDrain), y antes vkCreateBuffer / vkCreateShaderModule (TileManager::CreatePipeline).
                      # Consultas del dispositivo fisico, requisitos de memoria y objetos NUEVOS: ningun paquete encolado
                      # puede nombrarlos (un handle solo se reutiliza tras su destruccion, que va en orden en el flujo),
                      # no tocan pools de comandos ni parametros sincronizados externamente. Al quitar la primera, la
                      # espera pasaba a la siguiente (vkCreateImage, vkGetImage*MemoryRequirements): todas juntas.
                      }
    # (drenar-directas) Las nuevas, con interruptor KYTY_DRENAR_DIRECTAS (por defecto 1: sin vaciar; =0 como antes).
    NEW_NO_DRAIN = {'vkCreateImage', 'vkCreateBuffer', 'vkCreateBufferView', 'vkCreateShaderModule',
                      'vkCreatePipelineLayout', 'vkCreateGraphicsPipelines', 'vkCreateComputePipelines',
                      'vkGetImageMemoryRequirements', 'vkGetImageMemoryRequirements2', 'vkGetImageMemoryRequirements2KHR',
                      'vkGetBufferMemoryRequirements', 'vkGetBufferMemoryRequirements2', 'vkGetBufferMemoryRequirements2KHR',
                      'vkGetImageSparseMemoryRequirements', 'vkGetImageSparseMemoryRequirements2',
                      'vkGetImageSparseMemoryRequirements2KHR', 'vkGetDeviceBufferMemoryRequirements',
                      'vkGetDeviceBufferMemoryRequirementsKHR', 'vkGetDeviceImageMemoryRequirements',
                      'vkGetDeviceImageMemoryRequirementsKHR', 'vkGetDeviceImageSparseMemoryRequirements',
                      'vkGetDeviceImageSparseMemoryRequirementsKHR', 'vkGetImageSubresourceLayout'}
    def new_no_drain(name):
        # (drenar-directas) Todo vkGetPhysicalDevice* / vkEnumerate*: capacidades del dispositivo fisico, sin estado.
        return name in NEW_NO_DRAIN or name.startswith('vkGetPhysicalDevice') or name.startswith('vkEnumerate')
    # Live `tracem`: a GPU timestamp after each emulator-side work command (LiveTrace::VulkanMark);
    # the ids are the tags tools/local/live-trace.py marks prints by name.
    MARK_IDS = {'vkCmdDispatch': 1, 'vkCmdDispatchIndirect': 2, 'vkCmdDispatchBase': 3,
                'vkCmdCopyBuffer': 10, 'vkCmdCopyBuffer2': 11, 'vkCmdCopyImage': 12, 'vkCmdCopyImage2': 13,
                'vkCmdCopyBufferToImage': 14, 'vkCmdCopyBufferToImage2': 15,
                'vkCmdCopyImageToBuffer': 16, 'vkCmdCopyImageToBuffer2': 17,
                'vkCmdFillBuffer': 20, 'vkCmdUpdateBuffer': 21,
                'vkCmdClearColorImage': 30, 'vkCmdClearDepthStencilImage': 31, 'vkCmdClearAttachments': 32,
                'vkCmdBlitImage': 40, 'vkCmdBlitImage2': 41, 'vkCmdResolveImage': 42, 'vkCmdResolveImage2': 43,
                'vkCmdPipelineBarrier': 50, 'vkCmdPipelineBarrier2': 51}
    declarations, installs, names, deferred = [], [], [], []
    stubs, stub_installs, tej_cases = [], [], []  # (tej-repro)
    section = header.read_text().split('class DispatchLoaderDynamic :', 1)[1].split(
        'DispatchLoaderDynamic()', 1)[0]
    for line in section.splitlines():
        if line.lstrip().startswith('#'):
            declarations.append(line.strip())
            installs.append(line.strip())
            stubs.append(line.strip())
            stub_installs.append(line.strip())
            tej_cases.append(line.strip())
            continue
        match = re.match(r'\s*PFN_(vk\w+)\s+\1\s*=\s*0;', line)
        if not match: continue
        name = match[1]
        element = commands[name]
        while element.get('alias'): element = commands[element.get('alias')]
        params = [p for p in element.findall('param') if vulkan(p)]
        pnames = [p.findtext('name') for p in params]
        ret = element.findtext('proto/type')
        copies = []
        args = []
        # Besides vkCmd*, calls that must keep their order relative to recorded commands
        # but need no result: queue them instead of draining.
        ok = (name.startswith('vkCmd') or name in ORDERED_HOST_CALLS) and ret == 'void'
        # A host allocator cannot be copied; the renderer never passes one. Such a call is
        # queued only without it (vkDestroyImageView drained the stream five times a frame).
        allocator = False
        for p in params:
            n, t, d = p.findtext('name'), p.findtext('type'), decl(p)
            if n == 'pAllocator' and t == 'VkAllocationCallbacks':
                allocator = True
                args.append('nullptr')
                continue
            if '*' not in d and '[' not in d:
                args.append(n)
                continue
            size = p.get('len')
            array = re.search(r'\[(\d+)\]', d)
            if array: size = array[1]
            # No pointer-to-pointer, output pointer, string or complex lengths.
            if ('**' in d or not d.startswith('const ') or not copyable(t) and t != 'void'):
                ok = False
            if size is None: size = '1'
            if not (size.isdigit() or size in pnames): ok = False
            if t == 'void' and size == '1': ok = False
            copies.append(f'auto copied_{n} = writer.Copy({n}, {size});')
            args.append('copied_' + n)
        names.append(name)
        mark_id = MARK_IDS.get(name[:-3] if name.endswith('KHR') else name)
        mark = (f'LiveTrace::VulkanMark(commandBuffer, {mark_id}, {"true" if mark_id < 10 else "false"}); '
                if mark_id is not None and ret == 'void' else '')
        declarations.append(f'static VKAPI_ATTR {ret} VKAPI_CALL Wrapped_{name}({", ".join(decl(p) for p in params)}) {{')
        # (tej-coser, KYTY_TEJ=3) Sonda por hilo: clase y argumentos escalares de 32 bits (sin handles ni VkDeviceSize).
        probe_cls = None
        base = name[:-3] if name.endswith('KHR') else name
        if re.match(r'vkCmd(Draw|ClearAttachments)', base): probe_cls = 'CDraw'
        elif re.match(r'vkCmdDispatch', base): probe_cls = 'CDispatch'
        elif re.match(r'vkCmd(Copy|Fill|ClearColorImage|ClearDepthStencilImage|Blit|Resolve|UpdateBuffer)', base): probe_cls = 'CCopy'
        elif re.match(r'vkCmdPipelineBarrier', base): probe_cls = 'CBarrier'
        elif base in ('vkCmdBeginRendering', 'vkCmdBeginRenderPass', 'vkCmdBeginRenderPass2'): probe_cls = 'CBegin'
        elif base in ('vkCmdEndRendering', 'vkCmdEndRenderPass', 'vkCmdEndRenderPass2'): probe_cls = 'CEnd'
        elif base == 'vkCmdExecuteCommands': probe_cls = 'CExec'
        elif re.match(r'vkCmdWriteTimestamp', base): probe_cls = 'CStamp'
        if probe_cls is not None and ret == 'void':
            scalars = [p.findtext('name') for p in params
                       if '*' not in decl(p) and '[' not in decl(p) and p.findtext('type') in ('uint32_t', 'int32_t', 'VkBool32')]
            # (vkCmdDraw* de la ruta de paquetes, renderDraw.cpp LocalDrawRecording::Record, da los mismos Id y escalares)
            declarations.append(f'    if (TejCoser::t_on) TejCoser::Call(TejCoser::Id("{base}"), TejCoser::{probe_cls}, '
                                '{' + ', '.join(f'static_cast<uint64_t>({n})' for n in scalars) + '});')
        # (tej-repro, KYTY_TEJ=3 paso A) Captura de draws y sus binds (trabajador), seguidor de estado (render) y, para
        # cada vkCmd*, un Stub_ que solo hashea (dispatcher de DESCARTE: la reproduccion en sombra nunca llega al driver).
        if name.startswith('vkCmd') and ret == 'void':
            rcat = None
            if re.match(r'vkCmd(BindPipeline|BindShaders)', base): rcat = 'CPipe'
            elif re.match(r'vkCmd(BindDescriptorSets|PushDescriptorSet|BindDescriptorBuffer|SetDescriptorBufferOffsets)', base): rcat = 'CSet'
            elif re.match(r'vkCmdPushConstants', base): rcat = 'CPush'
            elif re.match(r'vkCmdBind(VertexBuffers|IndexBuffer)', base): rcat = 'CVbib'
            elif re.match(r'vkCmdSet', base) and not re.match(r'vkCmdSet(Event|Performance|Checkpoint|DeviceMask)', base): rcat = 'CDyn'
            elif re.match(r'vkCmd(Draw|ClearAttachments)', base): rcat = 'CDraw'
            custom_push = name in ('vkCmdPushDescriptorSetKHR', 'vkCmdPushDescriptorSet')
            rparts, rok = [], rcat is not None and len(params) > 0 and params[0].findtext('type') == 'VkCommandBuffer'
            for p in params[1:] if rok else []:
                n, t, d = p.findtext('name'), p.findtext('type'), decl(p)
                tt = types.get(t)
                is_handle = tt is not None and tt.get('category') == 'handle'
                if '*' not in d and '[' not in d:
                    if tt is not None and tt.get('category') in ('struct', 'union'): rok = False; break
                    rparts.append(('v', n, t, is_handle, None))
                    continue
                size = p.get('len')
                array = re.search(r'\[(\d+)\]', d)
                if array: size = array[1]
                if '**' in d or not d.startswith('const ') or size is None or not (size.isdigit() or size in pnames):
                    rok = False; break
                if t == 'void': nbytes = f'static_cast<size_t>({size})'
                elif flat(t): nbytes = f'static_cast<size_t>({size}) * sizeof({t})'
                else: rok = False; break
                rparts.append(('a', n, t, is_handle, nbytes))
            # (paso A2) como forma su ranura (tej-repro.h Mode): el estado que Vulkan guarda, nunca el valor.
            first = params[1].findtext('name') if len(params) > 1 else ''
            if rcat == 'CDraw': rmode = 'MDrawI' if 'Indexed' in base else 'MDraw'
            elif re.match(r'vkCmdBindPipeline$', base): rmode = 'MPipe'
            elif re.match(r'vkCmdBindDescriptorSets$', base): rmode = 'MSets'
            elif re.match(r'vkCmdPushConstants$', base): rmode = 'MPush'
            elif re.match(r'vkCmdBindVertexBuffers2?(EXT)?$', base): rmode = 'MVb'
            elif re.match(r'vkCmdBindIndexBuffer2?(EXT)?$', base): rmode = 'MIb'
            elif first in ('firstBinding', 'faceMask', 'firstViewport', 'firstScissor', 'firstAttachment',
                           'firstExclusiveScissor', 'firstDiscardRectangle'): rmode = 'MK0'
            else: rmode = 'MNone'
            def rec_body(capture):
                out = [f'TejRepro::Rec r_(TejCoser::Id("{name}"), TejRepro::{rcat}, {capture}, TejRepro::{rmode});']
                for kind, n, t, h, nbytes in rparts:
                    hv = 'true' if h else 'false'
                    out.append(f'r_.V(TejRepro::W({n}), {hv});' if kind == 'v' else f'r_.A({n}, {nbytes}, {hv});')
                out.append('r_.Done();')
                return ' '.join(out)
            push_args = ', '.join(p.findtext('name') for p in params[1:])
            if custom_push:
                declarations.append(f'    if (TejRepro::t_rec) TejPushDescriptors(true, TejCoser::Id("{name}"), {push_args});')
                stub_body = f'TejPushDescriptors(false, TejCoser::Id("{name}"), {push_args});'
            elif rcat is not None and rok:
                declarations.append(f'    if (TejRepro::t_rec) {{ {rec_body("true")} }}')
                stub_body = rec_body('false')
                dec = []
                for i, (kind, n, t, h, nbytes) in enumerate(rparts):
                    dec.append(f'const auto a{i} = TejRepro::From<{t}>(*p++);' if kind == 'v'
                               else f'const auto* a{i} = TejRepro::Arr<{t}>(p, e);')
                call = ', '.join(['cb'] + [f'a{i}' for i in range(len(rparts))])
                tej_cases.append(f'case TejCoser::Id("{name}"): {{ if (e - p < {sum(1 for r in rparts)}) return false; '
                                 f'{" ".join(dec)} if (p > e) return false; d.{name}({call}); return true; }}')
            elif rcat is not None:
                declarations.append(f'    if (TejRepro::t_rec) TejRepro::Bad(TejCoser::Id("{name}"), TejRepro::{rcat}, "{name}");')
                stub_body = f'TejRepro::Bad(TejCoser::Id("{name}"), TejRepro::{rcat}, "{name}");'
            else:
                stub_body = ''
            stubs.append(f'static VKAPI_ATTR void VKAPI_CALL Stub_{name}({", ".join(decl(p) for p in params)}) {{ {stub_body} }}')
            stub_installs.append(f'stub.{name} = Stub_{name};')
        # Commands that do GPU work or synchronize: unchanged between two barriers = none in between.
        if re.match(r'vkCmd(Draw|Dispatch|Copy|Fill|Clear|Blit|Resolve|UpdateBuffer|BeginRendering|PipelineBarrier|WriteTimestamp|ExecuteCommands)', name):
            declarations.append('    ++g_work_calls;')
        # Commands that change memory or images (not barriers, render pass begins, timestamps).
        if re.match(r'vkCmd(Draw|Dispatch|Copy|Fill|Clear|Blit|Resolve|UpdateBuffer|ExecuteCommands)', name):
            declarations.append('    ++g_writing_calls;')
        # Local diagnostic (live census): barriers by the code that records them.
        if name.startswith('vkCmdPipelineBarrier'):
            declarations.append('    if (LiveCensus::g_on.load(std::memory_order_relaxed) && LiveCensus::g_render) '
                                'LiveCensus::Add(LiveCensus::Barrier, reinterpret_cast<uint64_t>(__builtin_return_address(0)), '
                                f'{1 if "2" in name else 0} | LiveCensus::g_queue, 0);')
        if ok:
            deferred.append(name)
            mutates_state = (name.startswith('vkCmdSet') or name.startswith('vkCmdBindPipeline') or
                             name.startswith('vkCmdBindShaders') or name.startswith('vkCmdExecute') or
                             name.startswith('vkCmdBeginRenderPass') or name.startswith('vkCmdNextSubpass'))
            invalidate = 'InvalidateRawState(); ' if mutates_state else ''
            # (Copiado/adaptado de DevList1454/KytyPS5 weave-base, GPL-2) captura en lambda para poder ir al stream
            # o al buffer aparte de un worker del weave (ApartStream; weave-recording.inc).
            declarations.append('    auto capture = [&](Writer& writer) {')
            declarations.extend('        ' + c for c in copies)
            declarations.append(f'        writer.Command([=] {{ {invalidate}original.{name}({", ".join(args)}); }});')
            declarations.append('    };')
            declarations.append('    if (auto* stream = pAllocator == nullptr ? RecordingStream() : nullptr) {'
                                if allocator else '    if (auto* stream = RecordingStream()) {')
            declarations.append(f'        if (stream->Enqueue(capture)) {{ {mark}return; }}')
            if name.startswith('vkCmd'):
                declarations.append('    } else if (auto* apart = ApartStream()) [[unlikely]] {')
                declarations.append('        apart->Enqueue(capture);')
                declarations.append('        return;')
            declarations.append('    }')
        # (weave-base) Una orden sobre el marcador aparte que no se pudo grabar no llega al driver: falla el buffer.
        if params and params[0].findtext('type') == 'VkCommandBuffer' and params[0].findtext('name') == 'commandBuffer':
            fail_value = '' if ret == 'void' else ' VK_ERROR_UNKNOWN' if ret == 'VkResult' else ' {}'
            declarations.append('    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); '
                                f'return{fail_value}; }}')
        # A progress query observes previously submitted work and neither
        # accesses a command pool nor executes commands still being recorded.
        # Preserve the real query; do not wait for our CPU recording queue.
        if new_no_drain(name) and name not in NO_DRAIN_CALLS:
            declarations.append('    if (!SinVaciarDirectas()) BeforeDirect();')
        elif name not in NO_DRAIN_CALLS:
            declarations.append('    BeforeDirect();')
        if mark:
            declarations.append(f'    original.{name}({", ".join(pnames)});')
            declarations.append(f'    {mark}')
        else:
            declarations.append(f'    return original.{name}({", ".join(pnames)});')
        declarations.append('}')
        installs.append(f'if (original.{name}) dispatcher.{name} = Wrapped_{name};')
    return ('// Generated; edit generate-vulkan-recording.py, not this file.\n' +
            '\n'.join(declarations) + '\nvoid InstallDispatch() {\n' +
            'auto& dispatcher = VULKAN_HPP_DEFAULT_DISPATCHER;\noriginal = dispatcher;\n' +
            '\n'.join(installs) + '\n}\n' +
            '// (tej-repro) Dispatcher de descarte y reproduccion de una llamada capturada.\n' +
            '\n'.join(stubs) + '\nvoid InstallTejStub(vk::detail::DispatchLoaderDynamic& stub) {\n' +
            '\n'.join(stub_installs) + '\n}\n' +
            'bool TejReplayCall(uint32_t id, const uint64_t*& p, const uint64_t* e, VkCommandBuffer cb, '
            'const vk::detail::DispatchLoaderDynamic& d) {\nswitch (id) {\n' +
            '\n'.join(tej_cases) + '\ndefault: return false;\n}\n}\n'), names, deferred


if __name__ == '__main__':
    result, names, deferred = generate(Path(sys.argv[1]), Path(sys.argv[2]))
    Path(sys.argv[3]).write_text(result)
    print(f'Vulkan recording: {len(deferred)} copied commands, {len(names)} guarded dispatcher entries')
