Testirano na: Xubuntu 24.04, Linux 6.6.163 (vanilla), x86_64.

KERNEL (sistemski poziv, broj 455)
  Patch nad originalnim kernelom 6.6.163 sa kernel.org (sadrži i hello_world, 454).

    tar xf linux-6.6.163.tar.xz && cd linux-6.6.163
    patch -p1 < ../kernel/linux-6.6.163-my_threads.patch
    cp /boot/config-$(uname -r) .config
    scripts/config --set-str SYSTEM_TRUSTED_KEYS "" --set-str SYSTEM_REVOCATION_KEYS ""
    scripts/config -d DEBUG_INFO_BTF -e DEBUG_INFO_NONE
    scripts/config --set-str LOCALVERSION "-mythreads"
    make olddefconfig
    make -j$(nproc) bindeb-pkg
    sudo dpkg -i ../linux-image-6.6.163-mythreads_*.deb ../linux-headers-6.6.163-mythreads_*.deb

Umesto patcha, izmene mogu da se unesu i ručno: kernel/my_threads.c kopirati u kernel/, a kernel/uapi_my_threads.h u include/uapi/linux/my_threads.h, pa u init/Kconfig, kernel/Makefile, kernel/sys_ni.c, arch/x86/entry/syscalls/syscall_64.tbl i include/linux/syscalls.h dodati linije koje se u patch fajlu vide sa znakom + (samo one koje se odnose na my_threads).

  Zatim restart i izbor novog kernela u GRUB-u. Opcija CONFIG_MY_THREADS_SYSCALL je
  podrazumevano uključena.

MODUL (module/)
  Prevodi se za kernel koji trenutno radi (potreban je linux-headers paket).

    cd module && make
    sudo insmod my_threads_mod.ko      # pravi uređaj /dev/my_threads
    sudo rmmod my_threads_mod


APLIKACIJA (app/)
  Konzolna aplikacija: tabela niti i zbirni podaci.

    cd app && make
    ./my_threads --syscall PID        
    ./my_threads --module PID          
    opciono: --sort tid|cpu|ctx
    Za tuđe procese potreban je sudo.


DEMO (demo/)
  Višenitni program (pthread) sa nitima različitog ponašanja, ispisuje svoj PID i TID-ove.

    cd demo && make
    ./demo_threads [trajanje_u_sekundama]


STRUKTURA
  include/my_threads.h   zajednički format podataka (kernel, modul, aplikacija)
  kernel/                patch i kopije fajlova sistemskog poziva
  module/  app/  demo/   kernel modul, aplikacija, demo
