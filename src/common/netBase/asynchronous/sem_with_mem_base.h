#ifndef _SEM_MEM_BASE_H_
#define _SEM_MEM_BASE_H_
#include <string.h>
#include <semaphore.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/time.h>
#include <string>

#include <sys/types.h>
#include <unistd.h>
#include <atomic>


template <typename T>
class sem_with_mem
{
public:
    sem_with_mem(std::string shm_name, std::string sem_prod_name, std::string sem_cons_name) : vdev(nullptr), semCons(NULL), semProd(NULL), shm_fd(-1),
                                                                                               name_shm(shm_name), name_sem_prod(sem_prod_name), name_sem_cons(sem_cons_name)
    {
    }

    virtual ~sem_with_mem()
    {
        int old_refs = vdev->refs.fetch_sub(1, std::memory_order_release);
        printf("sem_with_mem::~sem_with_mem() ref %d\n", old_refs);

        // 释放实例资源
        if (semCons)
        {
            sem_close(semCons);
        }

        if (semProd)
        {
            sem_close(semProd);
        }

        if (shm_fd > 0)
        {
            struct stat shm_stat = {};
            if (fstat(shm_fd, &shm_stat) == -1)
            {
                perror("fstat");
            }

            if (munmap(vdev, shm_stat.st_size) == -1)
            {
                perror("munmap error");
            }

            close(shm_fd);
        }

        if (old_refs == 1)
        {
            if (semCons)
            {
                sem_unlink(name_sem_cons.data()); 
            }

            if (semProd)
            {
                sem_unlink(name_sem_prod.data()); 
            }
            
            if (shm_fd > 0)
            {
                shm_unlink(name_shm.data()); 
            }
        }

        printf("sem_with_mem::~sem_with_mem()\n");
    }

    int wait(T &leftT)
    {
        int ret = sem_wait(semCons);
        if (ret < 0)
        {
            return ret;
        }

        leftT = vdev->mem_ptr[vdev->tail % vdev->block_nums];
        vdev->tail++;

        ret = sem_post(semProd);
        if (ret < 0)
        {
            return ret;
        }

        return 0;
    }

    int wait(T &leftT, int timeOutMs)
    {
        // 计算超时时间
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += timeOutMs / 1000;
        ts.tv_nsec += (timeOutMs % 1000) * 1000000;
        if (ts.tv_nsec > 1000 * 1000 * 1000)
        {
            ts.tv_sec += 1;
            ts.tv_nsec -= 1000 * 1000 * 1000;
        }

        if (sem_timedwait(semCons, &ts) < 0)
        {
            return -1;
        }

        leftT = vdev->mem_ptr[vdev->tail % vdev->block_nums];
        vdev->tail++;

        if (sem_post(semProd) < 0)
        {
            perror("sem_post failed");
            return -1;
        }

        return 0;
    }

    int post(T &rightT)
    {
        int leftT;
        if (sem_getvalue(semProd, &leftT) < 0)
        {
            perror("sem_getvalue failed");
            return -1;
        }

        int ret = sem_wait(this->semProd);
        if (ret < 0)
        {
            return ret;
        }

        this->vdev->mem_ptr[vdev->head % vdev->block_nums] = rightT;
        this->vdev->head++;

        ret = sem_post(this->semCons);
        if (ret < 0)
        {
            return ret;
        }

        return 0;
    }

    int post(T &rightT, int timeOutMs)
    {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += timeOutMs / 1000;
        ts.tv_nsec += (timeOutMs % 1000) * 1000000;
        if (ts.tv_nsec > 1000 * 1000 * 1000)
        {
            ts.tv_sec += 1;
            ts.tv_nsec -= 1000 * 1000 * 1000;
        }

        int ret = sem_timedwait(this->semProd, &ts);
        if (ret < 0)
        {
            return -1;
        }

        this->vdev->mem_ptr[vdev->head % vdev->block_nums] = rightT;
        this->vdev->head++;

        ret = sem_post(this->semCons);
        if (ret < 0)
        {
            return -1;
        }

        return 0;
    }

    int sem_shm_create(int block_nums = 1)
    {
        this->semCons = sem_open(name_sem_cons.data(), O_RDWR | O_CREAT | O_EXCL, 0666, 0);
        if (this->semCons == SEM_FAILED)
        {
            if (errno == EEXIST)
            {
                this->semCons = sem_open(name_sem_cons.data(), O_RDWR);
                if (this->semCons == SEM_FAILED)
                {
                    perror("error sem_open %s\n", name_sem_cons.data());
                    return -1;
                }
            }else{
                perror("sem_open\n");
                return -1;
            }
        }

        this->semProd = sem_open(name_sem_prod.data(), O_RDWR | O_CREAT | O_EXCL, 0666, block_nums);
        if (this->semProd == SEM_FAILED && errno == EEXIST)
        {
            this->semProd = sem_open(name_sem_prod.data(), O_RDWR);
            if (this->semProd == SEM_FAILED)
            {
                perror("error sem_open %s\n", name_sem_prod.data());
                return -1;
            }

            int prodNums;
            sem_getvalue(semProd, &prodNums);

            if (prodNums > block_nums)
            {
                printf("error prodNums %d > block_nums %d\n", prodNums, block_nums);
                while (prodNums-- > 1)
                {
                    sem_wait(semProd);
                }
            }
        }

        if (this->semCons == SEM_FAILED || this->semProd == SEM_FAILED)
        {
            perror("error create sem error\n");
            return -1;
        }

        this->shm_fd = shm_open(name_shm.data(), O_EXCL | O_CREAT | O_RDWR, 0666);
        if (this->shm_fd == -1)
        {
            if (errno == EEXIST)
            {
                this->shm_fd = shm_open(name_shm.data(), O_EXCL | O_RDWR, 0);
                if (this->shm_fd < 0)
                {
                    perror("error shm_open\n");
                    return -1;
                }

                struct stat shm_stat;
                if (fstat(this->shm_fd, &shm_stat) == -1)
                {
                    perror("error fstat\n");
                    return -1;
                }

                int shm_size = shm_stat.st_size;

                this->vdev = (MEM_HANDLE *)mmap(NULL, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED, this->shm_fd, 0);
                if (this->vdev == MAP_FAILED)
                {
                    perror("mmap error \n");
                    return -1;
                }

                std::atomic_fetch_add_explicit(&vdev->refs, 1, std::memory_order_acquire);
                return 0;
            }
            else
            {
                perror("error shm_open error\n");
                return -1;
            }
        }

        int shm_size = sizeof(MEM_HANDLE) + sizeof(T) * block_nums;
        if (ftruncate(this->shm_fd, shm_size) < 0)
        {
            perror("error ftruncate\n");
            return -1;
        }

        this->vdev = (MEM_HANDLE *)mmap(NULL, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED, this->shm_fd, 0);
        if (this->vdev == MAP_FAILED)
        {
            perror("mmap error \n");
            return -1;
        }

        this->vdev->block_nums = block_nums;

        this->vdev->head = 0;
        this->vdev->tail = 0;
        std::atomic_store(&vdev->refs, 1);


        return 0;
    }

protected:
    typedef struct shm_sem_handle
    {
        std::atomic<int> refs;
        int head, tail;
        int block_nums;
        T mem_ptr[];
    } MEM_HANDLE;

    MEM_HANDLE *vdev;
    sem_t *semCons;
    sem_t *semProd;
    int shm_fd;

    std::string name_shm, name_sem_prod, name_sem_cons;
};

#endif