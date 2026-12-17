#!/system/bin/sh
umask 022
{
  id
  mount -o rw,remount /system

  cp /data/local/tmp/su /system/xbin/su.new
  chown 0:0 /system/xbin/su.new
  chgrp 2000 /system/xbin/su.new
  chmod 4750 /system/xbin/su.new
  chcon u:object_r:system_file:s0 /system/xbin/su.new 2>/dev/null
  mv -f /system/xbin/su.new /system/xbin/su

  cp /data/local/tmp/rootd /system/xbin/rootd.new
  chown 0:0 /system/xbin/rootd.new
  chmod 755 /system/xbin/rootd.new
  chcon u:object_r:system_file:s0 /system/xbin/rootd.new 2>/dev/null
  mv -f /system/xbin/rootd.new /system/xbin/rootd

  mkdir -p /system/etc/init
  cp /data/local/tmp/rootd.rc /system/etc/init/rootd.rc
  chown 0:0 /system/etc/init/rootd.rc
  chmod 644 /system/etc/init/rootd.rc
  chcon u:object_r:system_file:s0 /system/etc/init/rootd.rc 2>/dev/null

  [ -S /dev/socket/rootd ] || /system/xbin/rootd --daemon

  ls -l /system/xbin/su /system/xbin/rootd /system/etc/init/rootd.rc
  ps | grep rootd
  sync
  echo ROOT_INSTALL_DONE
} > /dev/su_install.log 2>&1
chmod 644 /dev/su_install.log
