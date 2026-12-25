/* dns-updown.cmd - uses the VPN's DNS servers while OpenVPN is connected.
 *
 * In the OpenVPN configuration:   dns-updown force
 *
 * On connect it saves %ETC%\RESOLV2 in %ETC%\RESOLV2.VPN and writes the
 * servers sent by the VPN to RESOLV2.  On disconnect it restores the original.
 * If OpenVPN was killed or OS/2 crashed, run:   dns-updown restore
 */
parse upper arg action .
env = 'OS2ENVIRONMENT'
call RxFuncAdd 'SysFileDelete', 'RexxUtil', 'SysFileDelete'

etc = value('ETC',, env)
if etc = '' then call fail 'ETC is not set'
if pos(';', etc) > 0 then etc = left(etc, pos(';', etc) - 1)
etc = strip(etc, 'T', '\')
conf = etc'\RESOLV2'
save = etc'\RESOLV2.VPN'
nl = '0D0A'x

if action = '' then
   select
      when get('script_type') = 'dns-up'   then action = 'UP'
      when get('script_type') = 'dns-down' then action = 'RESTORE'
      otherwise nop
   end

select
   when action = 'UP' then call connect
   when action = 'RESTORE' then call restore
   otherwise
      say 'OpenVPN runs this script.  To undo it by hand: dns-updown restore'
      exit 1
end
exit 0

/* ---------------------------------------------------------------------- */
connect:
   /* the first DNS server entry that OS/2 can use */
   servers = ''
   do n = 1 while servers = '' & get('dns_server_'n'_address_1') <> ''
      how = get('dns_server_'n'_transport')
      if how <> '' & how <> 'plain' then iterate
      do a = 1 while get('dns_server_'n'_address_'a) <> ''
         ip = get('dns_server_'n'_address_'a)
         port = get('dns_server_'n'_port_'a)
         if is_ipv4(ip) & (port = '' | port = 53) & words(servers) < 3 then
            servers = servers ip
      end
   end
   if servers = '' then do
      say 'dns-updown: the VPN sent no DNS server that OS/2 can use'
      return
   end

   domains = ''
   do n = 1 while get('dns_search_domain_'n) <> ''
      d = get('dns_search_domain_'n)
      if verify(d, 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_') = 0 then
         domains = domains d
   end

   call load_save
   if have_save & exists(conf) then
      if read_file(conf) == ours then nop    /* still ours: keep the first original */
      else have_save = 0
   else have_save = 0
   if \have_save then do
      missing = \exists(conf)
      original = ''
      if \missing then original = read_file(conf)
   end

   /* keep other lines, such as "options" and the domain */
   text = ''
   rest = original
   if missing & exists(etc'\RESOLV') then rest = read_file(etc'\RESOLV')
   do while rest <> ''
      parse var rest line '0A'x rest
      line = strip(translate(line, '  ', '0D1A'x))
      key = translate(word(line, 1))
      if line = '' | key = 'NAMESERVER' then iterate
      if domains <> '' & (key = 'DOMAIN' | key = 'SEARCH') then iterate
      text = text || line || nl
   end
   if words(domains) = 1 then text = text'domain' strip(domains)nl
   if words(domains) > 1 then text = text'search' strip(domains)nl
   do n = 1 to words(servers)
      text = text'nameserver' word(servers, n)nl
   end

   size = length(original)
   if missing then size = 'none'
   call write_file save, 'OVPNDNS' size || nl || original || text
   call write_file conf, text
   say 'dns-updown: using DNS server(s)' strip(servers)
   call remind
   return

/* ---------------------------------------------------------------------- */
restore:
   call load_save
   if \have_save then do
      say 'dns-updown: nothing to restore'
      return
   end
   now = ours                              /* a missing file is restored too */
   if exists(conf) then now = read_file(conf)
   if now \== ours then
      say 'dns-updown:' conf 'was changed by another program, left as it is'
   else if missing then do
      call SysFileDelete conf
      say 'dns-updown: removed' conf', which did not exist before'
   end
   else do
      call write_file conf, original
      say 'dns-updown: restored' conf
      call remind
   end
   call SysFileDelete save
   return

/* most programs read RESOLV2 only when they start */
remind:
   say 'dns-updown: close and restart programs that are already open, such as'
   say '            your browser, or they keep using the old DNS servers'
   return

/* sets have_save, missing, original and ours */
load_save:
   have_save = 0
   if \exists(save) then return
   all = read_file(save)
   parse var all head (nl) data
   parse var head tag size .
   if tag <> 'OVPNDNS' then return
   missing = (size = 'none')
   if missing then size = 0
   if \datatype(size, 'W') then return
   if size > length(data) then return
   original = left(data, size)
   ours = substr(data, size + 1)
   have_save = 1
   return

get:
   return value(arg(1),, env)

is_ipv4: procedure
   parse arg a.1 '.' a.2 '.' a.3 '.' a.4
   do i = 1 to 4
      if a.i = '' | length(a.i) > 3 | verify(a.i, '0123456789') > 0 then return 0
      if a.i > 255 then return 0
   end
   return 1

exists: procedure
   parse arg file
   return stream(file, 'C', 'QUERY EXISTS') <> ''

read_file: procedure
   parse arg file
   if stream(file, 'C', 'OPEN READ') <> 'READY:' then call fail 'cannot read' file
   data = ''
   size = stream(file, 'C', 'QUERY SIZE')
   if size > 0 then data = charin(file, 1, size)
   call stream file, 'C', 'CLOSE'
   return data

write_file: procedure
   parse arg file, data
   call RxFuncAdd 'SysFileDelete', 'RexxUtil', 'SysFileDelete'
   if stream(file, 'C', 'QUERY EXISTS') <> '' then call SysFileDelete file
   if stream(file, 'C', 'OPEN WRITE') <> 'READY:' then call fail 'cannot write' file
   if charout(file, data, 1) <> 0 then call fail 'cannot write' file
   call stream file, 'C', 'CLOSE'
   return

fail:
   say 'dns-updown:' arg(1)
   exit 1
