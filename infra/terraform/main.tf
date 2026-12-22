terraform {
  required_version = ">= 1.5, < 2.0"
  required_providers {
    aws = {
      source  = "hashicorp/aws"
      version = "~> 6.0"
    }
  }
}

variable "region" {
  default = "ap-southeast-1"
}

variable "ssh_ipv4" {
  description = "Your public IPv4 address without a CIDR suffix"
  type        = string
  validation {
    condition     = can(cidrnetmask("${var.ssh_ipv4}/32"))
    error_message = "Enter one IPv4 address, for example 203.0.113.9."
  }
}

provider "aws" {
  region = var.region
  default_tags {
    tags = { Project = "scheduler-lab" }
  }
}

data "aws_vpc" "default" {
  default = true
}

data "aws_subnets" "default" {
  filter {
    name   = "vpc-id"
    values = [data.aws_vpc.default.id]
  }
  filter {
    name   = "default-for-az"
    values = ["true"]
  }
}

data "aws_ami" "ubuntu" {
  owners      = ["099720109477"] # Canonical
  most_recent = true
  filter {
    name   = "name"
    values = ["ubuntu/images/hvm-ssd-gp3/ubuntu-noble-24.04-amd64-server-*"]
  }
}

variable "public_key_path" {
  type    = string
  default = "~/.ssh/scheduler_lab.pub"
}

resource "aws_key_pair" "lab" {
  key_name_prefix = "scheduler-"
  public_key      = file(pathexpand(var.public_key_path))
}

resource "aws_security_group" "lab" {
  name_prefix = "scheduler-"
  vpc_id      = data.aws_vpc.default.id

  ingress {
    protocol    = "tcp"
    from_port   = 22
    to_port     = 22
    cidr_blocks = ["${var.ssh_ipv4}/32"]
  }

  egress {
    protocol    = "-1"
    from_port   = 0
    to_port     = 0
    cidr_blocks = ["0.0.0.0/0"]
  }
}

resource "aws_instance" "lab" {
  ami                         = data.aws_ami.ubuntu.id
  instance_type               = "t3.micro"
  subnet_id                   = sort(data.aws_subnets.default.ids)[0]
  associate_public_ip_address = true
  vpc_security_group_ids      = [aws_security_group.lab.id]
  key_name                    = aws_key_pair.lab.key_name
  tags                        = { Name = "scheduler-lab" }

  metadata_options {
    http_tokens = "required"
  }

  root_block_device {
    encrypted             = true
    delete_on_termination = true
    volume_size           = 12
    volume_type           = "gp3"
  }
}

output "host" {
  value = aws_instance.lab.public_ip
}

output "instance_id" {
  value = aws_instance.lab.id
}
